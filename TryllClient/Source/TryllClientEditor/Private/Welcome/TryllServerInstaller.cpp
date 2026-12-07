// Copyright (c) 2026 Tryll. All Rights Reserved.
// SPDX-License-Identifier: LicenseRef-Tryll
// This file is part of Tryll Engine and is licensed under the Tryll Engine License; see LICENSE.md shipped with this plugin. By using this file, you accept that License.

#include "Welcome/TryllServerInstaller.h"

#include "TryllManagedServerProcess.h"
#include "TryllServerCache.h"

#include "Async/Async.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformProcess.h"
#include "HttpModule.h"
#include "Interfaces/IHttpRequest.h"
#include "Interfaces/IHttpResponse.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"

#if PLATFORM_MAC
#include <CommonCrypto/CommonDigest.h>
#include <stdio.h>
#include <sys/stat.h>
#endif

DEFINE_LOG_CATEGORY_STATIC(LogTryllServerInstaller, Log, All);

// Named, not anonymous: UBT unity builds merge this file with others in the module.
namespace TryllServerInstallerPrivate
{
TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> ActiveRequest;
bool bBusy = false;
bool bInstalling = false;
bool bCancelRequested = false;
float ProgressFraction = 0.0f;
FString LastErrorText;

void Finish(bool bOk, const FString& Message, const TFunction<void(bool, const FString&)>& OnDone)
{
	bBusy = false;
	bInstalling = false;
	ProgressFraction = 0.0f;
	LastErrorText = bOk ? FString() : Message;
	if (bOk)
	{
		UE_LOG(LogTryllServerInstaller, Display, TEXT("[Tryll] %s"), *Message);
	}
	else
	{
		UE_LOG(LogTryllServerInstaller, Warning, TEXT("[Tryll] Server install failed: %s"), *Message);
	}
	if (OnDone)
	{
		OnDone(bOk, Message);
	}
}

/** A user cancel: not an error, so LastErrorText stays empty and the panel shows no failure. */
void FinishCancelled(const TFunction<void(bool, const FString&)>& OnDone)
{
	bBusy = false;
	bInstalling = false;
	bCancelRequested = false;
	ProgressFraction = 0.0f;
	LastErrorText.Reset();
	UE_LOG(LogTryllServerInstaller, Display, TEXT("[Tryll] Server download cancelled."));
	if (OnDone)
	{
		OnDone(false, TEXT("The server download was cancelled."));
	}
}

#if PLATFORM_MAC
void MarkExecutable(const FString& Path)
{
	const FTCHARToUTF8 Utf8(*Path);
	struct stat Info;
	if (::stat(Utf8.Get(), &Info) == 0)
	{
		::chmod(Utf8.Get(), static_cast<mode_t>((Info.st_mode & 07777) | S_IXUSR | S_IXGRP | S_IXOTH));
	}
}

bool RenamePath(const FString& From, const FString& To)
{
	const FTCHARToUTF8 FromUtf8(*From);
	const FTCHARToUTF8 ToUtf8(*To);
	return ::rename(FromUtf8.Get(), ToUtf8.Get()) == 0;
}
#endif

/**
 * Unpacks a verified zip into the cache and swaps it in for Version/Variant.
 * Runs on a worker thread. Returns the failure reason, or empty on success.
 * Zip slip is not re-checked: the bytes already matched the pinned SHA-256.
 */
FString InstallZip(const TArray<uint8>& Zip, const FString& Version, const FString& Variant)
{
#if PLATFORM_MAC
	const FString Dest = FTryllServerCache::VariantDir(Version, Variant);
	if (Dest.IsEmpty())
	{
		return TEXT("No per-user folder for the server install.");
	}
	IFileManager& FileManager = IFileManager::Get();
	const FString Suffix = FGuid::NewGuid().ToString(EGuidFormats::Digits).Left(8);
	const FString Staging = Dest + TEXT(".partial-") + Suffix;
	const FString ZipPath = Dest + TEXT(".download-") + Suffix + TEXT(".zip");
	FileManager.MakeDirectory(*FPaths::GetPath(Dest), /*Tree=*/true);
	if (!FFileHelper::SaveArrayToFile(Zip, *ZipPath))
	{
		return FString::Printf(TEXT("Could not write '%s'."), *ZipPath);
	}
	FileManager.MakeDirectory(*Staging, /*Tree=*/true);

	int32 ExitCode = -1;
	FString StdOut;
	FString StdErr;
	const FString Args = FString::Printf(TEXT("-x -k \"%s\" \"%s\""), *ZipPath, *Staging);
	const bool bRan = FPlatformProcess::ExecProcess(TEXT("/usr/bin/ditto"), *Args, &ExitCode, &StdOut, &StdErr);
	FileManager.Delete(*ZipPath, /*RequireExists=*/false, /*EvenReadOnly=*/true, /*Quiet=*/true);

	auto Fail = [&](const FString& Reason)
	{
		FileManager.DeleteDirectory(*Staging, /*RequireExists=*/false, /*Tree=*/true);
		return Reason;
	};
	if (!bRan || ExitCode != 0)
	{
		return Fail(FString::Printf(TEXT("Could not unpack the server zip (ditto exit code %d). %s"),
			ExitCode, *StdErr.TrimStartAndEnd()));
	}
	const FString Exe = Staging / FTryllManagedServerProcess::ServerExeName;
	if (!FPaths::FileExists(Exe))
	{
		return Fail(FString::Printf(TEXT("The zip has no %s."), FTryllManagedServerProcess::ServerExeName));
	}
	MarkExecutable(Exe);
	const FString ProdExe = Staging / TEXT("tryll_server_client_prod");
	if (FPaths::FileExists(ProdExe))
	{
		MarkExecutable(ProdExe);
	}

	if (FPaths::DirectoryExists(Dest))
	{
		const FString Old = Dest + TEXT(".old-") + Suffix;
		if (!RenamePath(Dest, Old))
		{
			return Fail(FString::Printf(TEXT("Could not replace '%s'."), *Dest));
		}
		FileManager.DeleteDirectory(*Old, /*RequireExists=*/false, /*Tree=*/true);
	}
	if (!RenamePath(Staging, Dest))
	{
		return Fail(FString::Printf(TEXT("Could not move the server into '%s'."), *Dest));
	}
	return FString();
#else
	(void)Zip;
	(void)Version;
	(void)Variant;
	return TEXT("The in-editor server download is available on Mac only.");
#endif
}
} // namespace TryllServerInstallerPrivate

bool FTryllServerInstaller::IsSupported()
{
#if PLATFORM_MAC
	return !FTryllServerCache::HostPlatform().IsEmpty();
#else
	return false;
#endif
}

bool FTryllServerInstaller::IsBusy()
{
	return TryllServerInstallerPrivate::bBusy;
}

bool FTryllServerInstaller::IsInstalling()
{
	return TryllServerInstallerPrivate::bInstalling;
}

float FTryllServerInstaller::Progress()
{
	return TryllServerInstallerPrivate::ProgressFraction;
}

const FString& FTryllServerInstaller::LastError()
{
	return TryllServerInstallerPrivate::LastErrorText;
}

FString FTryllServerInstaller::Sha256Hex(const uint8* Data, int64 Size)
{
#if PLATFORM_MAC
	CC_SHA256_CTX Context;
	CC_SHA256_Init(&Context);
	constexpr int64 Chunk = 1 << 30;
	for (int64 Offset = 0; Offset < Size; Offset += Chunk)
	{
		CC_SHA256_Update(&Context, Data + Offset, static_cast<CC_LONG>(FMath::Min(Chunk, Size - Offset)));
	}
	uint8 Digest[CC_SHA256_DIGEST_LENGTH] = {};
	CC_SHA256_Final(Digest, &Context);
	return BytesToHex(Digest, sizeof(Digest)).ToLower();
#else
	(void)Data;
	(void)Size;
	return FString();
#endif
}

void FTryllServerInstaller::Start(TFunction<void(bool bOk, const FString& Message)> OnDone)
{
	using namespace TryllServerInstallerPrivate;
	if (!IsSupported())
	{
		Finish(false, TEXT("The in-editor server download is available on Mac only."), OnDone);
		return;
	}
	if (bBusy)
	{
		if (OnDone)
		{
			OnDone(false, TEXT("A server download is already running."));
		}
		return;
	}
	const TOptional<FTryllServerPin> Pin = FTryllServerPin::LoadForPlugin();
	const FTryllServerPin::FVariant* Found =
		Pin.IsSet() ? Pin->FindForPlatform(FTryllServerCache::HostPlatform()) : nullptr;
	if (Found == nullptr)
	{
		Finish(false, TEXT("This plugin does not name a server build for this computer."), OnDone);
		return;
	}
	const FString BaseUrl = Pin->EffectiveBaseUrl();
	if (BaseUrl.IsEmpty())
	{
		Finish(false, TEXT("This plugin has no server download location."), OnDone);
		return;
	}

	bBusy = true;
	bInstalling = false;
	bCancelRequested = false;
	ProgressFraction = 0.0f;
	LastErrorText.Reset();

	const FString Version = Pin->Version;
	const FTryllServerPin::FVariant Variant = *Found;
	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("TryllClient"));
	const FString PluginVersion = Plugin.IsValid() ? Plugin->GetDescriptor().VersionName : FString();

	const TSharedRef<IHttpRequest, ESPMode::ThreadSafe> Request = FHttpModule::Get().CreateRequest();
	Request->SetVerb(TEXT("GET"));
	Request->SetURL(BaseUrl + Variant.File);
	Request->SetHeader(TEXT("User-Agent"), TEXT("TryllUnreal/") + PluginVersion);
	// Both delegates run on the game thread.
	Request->OnRequestProgress64().BindLambda(
		[Total = Variant.Size](FHttpRequestPtr /*Req*/, uint64 /*Sent*/, uint64 Received)
		{
			if (Total > 0)
			{
				ProgressFraction = FMath::Clamp(static_cast<float>(static_cast<double>(Received) / Total), 0.0f, 1.0f);
			}
		});
	Request->OnProcessRequestComplete().BindLambda(
		[Version, Variant, OnDone](FHttpRequestPtr /*Req*/, FHttpResponsePtr Response, bool bConnected)
		{
			ActiveRequest.Reset();
			if (bCancelRequested)
			{
				FinishCancelled(OnDone);
				return;
			}
			if (!bConnected || !Response.IsValid() || !EHttpResponseCodes::IsOk(Response->GetResponseCode()))
			{
				const FString Reason = Response.IsValid()
					? FString::Printf(TEXT("HTTP %d for %s"), Response->GetResponseCode(), *Variant.File)
					: FString(TEXT("The download failed or was cancelled."));
				Finish(false, Reason, OnDone);
				return;
			}
			bInstalling = true;
			TArray<uint8> Downloaded = Response->GetContent();
			AsyncTask(ENamedThreads::AnyBackgroundThreadNormalTask,
				[Bytes = MoveTemp(Downloaded), Version, Variant, OnDone]()
				{
					FString Error;
					if (Variant.Size > 0 && Bytes.Num() != Variant.Size)
					{
						Error = FString::Printf(TEXT("The server zip is %d bytes; this plugin expects %lld."),
							Bytes.Num(), Variant.Size);
					}
					else if (Variant.Sha256.IsEmpty()
						|| !FTryllServerInstaller::Sha256Hex(Bytes.GetData(), Bytes.Num())
							.Equals(Variant.Sha256, ESearchCase::IgnoreCase))
					{
						Error = TEXT("The server zip does not match this plugin. It was not installed.");
					}
					else
					{
						Error = InstallZip(Bytes, Version, Variant.Name);
					}
					AsyncTask(ENamedThreads::GameThread, [Error, Version, OnDone]()
					{
						Finish(Error.IsEmpty(),
							Error.IsEmpty() ? FString::Printf(TEXT("Tryll server %s installed."), *Version) : Error,
							OnDone);
					});
				});
		});
	ActiveRequest = Request;
	if (!Request->ProcessRequest())
	{
		ActiveRequest.Reset();
		Finish(false, TEXT("The download could not start."), OnDone);
	}
}

void FTryllServerInstaller::Cancel()
{
	using namespace TryllServerInstallerPrivate;
	if (ActiveRequest.IsValid())
	{
		bCancelRequested = true;
		ActiveRequest->CancelRequest();
	}
}
