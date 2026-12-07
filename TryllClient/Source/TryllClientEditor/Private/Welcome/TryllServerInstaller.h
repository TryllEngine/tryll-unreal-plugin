// Copyright (c) 2026 Tryll. All Rights Reserved.
// SPDX-License-Identifier: LicenseRef-Tryll
// This file is part of Tryll Engine and is licensed under the Tryll Engine License; see LICENSE.md shipped with this plugin. By using this file, you accept that License.

#pragma once

#include "CoreMinimal.h"

/**
 * Downloads, verifies and installs the Tryll server for a source-only Mac plugin
 * into FTryllServerCache (<app-data root>/server/<version>/<variant>). The Unreal
 * port of Unity's TryllServerInstaller: the zip named for this host in the
 * plugin's Resources/TryllServerPin.json is fetched with FHttpModule, its size and
 * SHA-256 must match the pin, then it is unpacked with /usr/bin/ditto and the
 * executables get their exec bit. No UI: the Welcome tab drives it and polls.
 *
 * Mac only. Windows plugins bundle their server, so IsSupported() is false there.
 */
class FTryllServerInstaller
{
public:
	static bool IsSupported();

	/** A download or install is running. */
	static bool IsBusy();

	/** True once the download finished and the zip is being checked and unpacked. */
	static bool IsInstalling();

	/** 0..1 while downloading. */
	static float Progress();

	/** Reason the last attempt failed; empty after a success or before any attempt. */
	static const FString& LastError();

	/**
	 * Starts the download for this host. OnDone runs on the game thread with the
	 * result and a message (the failure reason, or a success line).
	 */
	static void Start(TFunction<void(bool bOk, const FString& Message)> OnDone = nullptr);

	/** Cancels a running download. OnDone then reports bOk=false, but LastError() stays empty. */
	static void Cancel();

	/** Lowercase hex SHA-256 of Data; empty where no hash is available (non-Mac). */
	static FString Sha256Hex(const uint8* Data, int64 Size);
};
