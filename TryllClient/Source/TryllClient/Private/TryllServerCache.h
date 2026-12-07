// Copyright (c) 2026 Tryll. All Rights Reserved.
// SPDX-License-Identifier: LicenseRef-Tryll
// This file is part of Tryll Engine and is licensed under the Tryll Engine License; see LICENSE.md shipped with this plugin. By using this file, you accept that License.

#pragma once

#include "CoreMinimal.h"

/**
 * The server build a released plugin expects: <Plugin>/Resources/TryllServerPin.json,
 * the same schema as Unity's Editor/Install/TryllServerPin.json (written by the release
 * pipeline, never by hand). Each variant names a zip with its size and SHA-256 and an
 * optional "platform" ("win64" when absent). A development checkout has no pin.
 */
struct TRYLLCLIENT_API FTryllServerPin
{
	struct FVariant
	{
		FString Name;
		FString File;
		int64   Size = 0;
		FString Sha256;
		FString Platform;
	};

	FString Version;
	FString BaseUrl;
	FString Channel;
	TArray<FVariant> Variants;

	static const TCHAR* const FileName;
	/** Overrides base_url (CI smoke runs, tests). */
	static const TCHAR* const BaseUrlEnvVar;

	/** False (with OutError) when the JSON has no version or no variants. */
	static bool Parse(const FString& Json, FTryllServerPin& Out, FString& OutError);

	/** The pin shipped with this plugin, or unset (development checkout, unreadable file). */
	static TOptional<FTryllServerPin> LoadForPlugin();

	/** <PluginBaseDir>/Resources/TryllServerPin.json, or empty when the plugin is not found. */
	static FString PluginPinPath();

	/** The variant for Platform ("win64", "macos-arm64"), or nullptr. */
	const FVariant* FindForPlatform(const FString& Platform) const;

	/** BaseUrlEnvVar, else base_url; ends with '/', or empty. */
	FString EffectiveBaseUrl() const;
};

/**
 * Per-user folder where the editor installs a downloaded server:
 * <app-data root>/server/<version>/<variant>/. The app-data root is
 * %LOCALAPPDATA%\Tryll on Windows and ~/Library/Application Support/Tryll on Mac,
 * the same root the server uses. TRYLL_SERVER_CACHE overrides the server folder.
 */
struct TRYLLCLIENT_API FTryllServerCache
{
	static const TCHAR* const RootEnvVar;

	/** "win64", "macos-arm64", or empty on a host Tryll ships no server for. */
	static FString HostPlatform();

	/** Tryll app-data root; empty when the OS gives no home folder. */
	static FString AppDataRoot();

	/** <app-data root>/server, or the TRYLL_SERVER_CACHE override. */
	static FString Root();

	/** A version is used as a folder name: letters, digits and . - + _ only. */
	static bool IsSafeVersion(const FString& Version);

	/** Root()/<version>/<variant>; empty for an unsafe version or variant. */
	static FString VariantDir(const FString& Version, const FString& Variant);

	/** Installed server exe for Version (full preferred over lite), or empty. */
	static FString FindInstalledExe(const FString& Version, FString* OutVariant = nullptr);

	/** FindInstalledExe for the pin's version (else the plugin version), or empty. */
	static FString FindInstalledExeForPlugin(FString* OutVersion = nullptr, FString* OutVariant = nullptr);
};
