// Copyright (c) 2026 Tryll. All Rights Reserved.
// SPDX-License-Identifier: LicenseRef-Tryll
// This file is part of Tryll Engine and is licensed under the Tryll Engine License; see LICENSE.md shipped with this plugin. By using this file, you accept that License.

#include "TryllServerCache.h"

#include "TryllClientModule.h"
#include "TryllManagedServerProcess.h"

#include "Dom/JsonObject.h"
#include "HAL/PlatformMisc.h"
#include "HAL/PlatformProcess.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

const TCHAR* const FTryllServerPin::FileName      = TEXT("TryllServerPin.json");
const TCHAR* const FTryllServerPin::BaseUrlEnvVar = TEXT("TRYLL_SERVER_BASE_URL");
const TCHAR* const FTryllServerCache::RootEnvVar  = TEXT("TRYLL_SERVER_CACHE");

bool FTryllServerPin::Parse(const FString& Json, FTryllServerPin& Out, FString& OutError)
{
	Out = FTryllServerPin();
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
	if (!FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		OutError = TEXT("server pin is not valid JSON");
		return false;
	}
	Root->TryGetStringField(TEXT("version"), Out.Version);
	Root->TryGetStringField(TEXT("base_url"), Out.BaseUrl);
	Root->TryGetStringField(TEXT("channel"), Out.Channel);

	const TArray<TSharedPtr<FJsonValue>>* Items = nullptr;
	if (Root->TryGetArrayField(TEXT("variants"), Items) && Items != nullptr)
	{
		for (const TSharedPtr<FJsonValue>& Item : *Items)
		{
			const TSharedPtr<FJsonObject> Obj = Item.IsValid() ? Item->AsObject() : nullptr;
			if (!Obj.IsValid())
			{
				continue;
			}
			FVariant V;
			Obj->TryGetStringField(TEXT("name"), V.Name);
			Obj->TryGetStringField(TEXT("file"), V.File);
			Obj->TryGetNumberField(TEXT("size"), V.Size);
			Obj->TryGetStringField(TEXT("sha256"), V.Sha256);
			if (!Obj->TryGetStringField(TEXT("platform"), V.Platform) || V.Platform.IsEmpty())
			{
				V.Platform = TEXT("win64");
			}
			Out.Variants.Add(MoveTemp(V));
		}
	}
	if (Out.Version.IsEmpty() || Out.Variants.Num() == 0)
	{
		OutError = TEXT("server pin has no version or no variants");
		return false;
	}
	return true;
}

FString FTryllServerPin::PluginPinPath()
{
	const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("TryllClient"));
	if (!Plugin.IsValid())
	{
		return FString();
	}
	return FPaths::ConvertRelativePathToFull(FPaths::Combine(Plugin->GetBaseDir(), TEXT("Resources"), FileName));
}

TOptional<FTryllServerPin> FTryllServerPin::LoadForPlugin()
{
	const FString Path = PluginPinPath();
	FString Json;
	if (Path.IsEmpty() || !FPaths::FileExists(Path) || !FFileHelper::LoadFileToString(Json, *Path))
	{
		return TOptional<FTryllServerPin>();
	}
	FTryllServerPin Pin;
	FString Error;
	if (!Parse(Json, Pin, Error))
	{
		UE_LOG(LogTryll, Warning, TEXT("[Tryll] Ignoring unreadable server pin '%s': %s"), *Path, *Error);
		return TOptional<FTryllServerPin>();
	}
	return TOptional<FTryllServerPin>(MoveTemp(Pin));
}

const FTryllServerPin::FVariant* FTryllServerPin::FindForPlatform(const FString& Platform) const
{
	if (Platform.IsEmpty())
	{
		return nullptr;
	}
	for (const FVariant& V : Variants)
	{
		if (V.Platform.Equals(Platform, ESearchCase::CaseSensitive))
		{
			return &V;
		}
	}
	return nullptr;
}

FString FTryllServerPin::EffectiveBaseUrl() const
{
	FString Url = FPlatformMisc::GetEnvironmentVariable(BaseUrlEnvVar);
	if (Url.IsEmpty())
	{
		Url = BaseUrl;
	}
	if (!Url.IsEmpty() && !Url.EndsWith(TEXT("/")))
	{
		Url += TEXT("/");
	}
	return Url;
}

FString FTryllServerCache::HostPlatform()
{
#if PLATFORM_WINDOWS
	// UE 5.x is 64-bit only (PLATFORM_64BITS is deprecated in 5.8).
	return TEXT("win64");
#elif PLATFORM_MAC && PLATFORM_CPU_ARM_FAMILY
	return TEXT("macos-arm64");
#else
	return FString();
#endif
}

FString FTryllServerCache::AppDataRoot()
{
#if PLATFORM_MAC
	// Same root as the server's DefaultAppDataDir (DeploymentPolicy.cpp).
	FString Home = FPlatformMisc::GetEnvironmentVariable(TEXT("HOME"));
	if (Home.IsEmpty())
	{
		Home = FPlatformProcess::UserHomeDir();
	}
	if (Home.IsEmpty())
	{
		return FString();
	}
	return Home / TEXT("Library") / TEXT("Application Support") / TEXT("Tryll");
#else
	const FString Local = FPlatformMisc::GetEnvironmentVariable(TEXT("LOCALAPPDATA"));
	return Local.IsEmpty() ? FString() : Local / TEXT("Tryll");
#endif
}

FString FTryllServerCache::Root()
{
	const FString Overridden = FPlatformMisc::GetEnvironmentVariable(RootEnvVar);
	if (!Overridden.IsEmpty())
	{
		return FPaths::ConvertRelativePathToFull(Overridden);
	}
	const FString AppData = AppDataRoot();
	return AppData.IsEmpty() ? FString() : AppData / TEXT("server");
}

bool FTryllServerCache::IsSafeVersion(const FString& Version)
{
	if (Version.IsEmpty() || Version == TEXT(".") || Version == TEXT(".."))
	{
		return false;
	}
	for (const TCHAR C : Version)
	{
		const bool bAsciiAlnum = (C >= 'a' && C <= 'z') || (C >= 'A' && C <= 'Z') || (C >= '0' && C <= '9');
		if (!bAsciiAlnum && C != '.' && C != '-' && C != '+' && C != '_')
		{
			return false;
		}
	}
	return true;
}

FString FTryllServerCache::VariantDir(const FString& Version, const FString& Variant)
{
	const FString CacheRoot = Root();
	if (CacheRoot.IsEmpty() || !IsSafeVersion(Version) || !IsSafeVersion(Variant))
	{
		return FString();
	}
	return CacheRoot / Version / Variant;
}

FString FTryllServerCache::FindInstalledExe(const FString& Version, FString* OutVariant)
{
	static const TCHAR* const VariantsByPreference[] = { TEXT("full"), TEXT("lite") };
	for (const TCHAR* Variant : VariantsByPreference)
	{
		const FString Dir = VariantDir(Version, Variant);
		if (Dir.IsEmpty())
		{
			continue;
		}
		const FString Exe = Dir / FTryllManagedServerProcess::ServerExeName;
		if (FPaths::FileExists(Exe))
		{
			if (OutVariant != nullptr)
			{
				*OutVariant = Variant;
			}
			return Exe;
		}
	}
	return FString();
}

FString FTryllServerCache::FindInstalledExeForPlugin(FString* OutVersion, FString* OutVariant)
{
	FString Version;
	if (const TOptional<FTryllServerPin> Pin = FTryllServerPin::LoadForPlugin())
	{
		Version = Pin->Version;
	}
	else if (const TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("TryllClient")))
	{
		Version = Plugin->GetDescriptor().VersionName;
	}
	if (OutVersion != nullptr)
	{
		*OutVersion = Version;
	}
	return Version.IsEmpty() ? FString() : FindInstalledExe(Version, OutVariant);
}
