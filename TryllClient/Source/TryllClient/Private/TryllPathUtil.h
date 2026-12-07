// Copyright (c) 2026 Tryll. All Rights Reserved.
// SPDX-License-Identifier: LicenseRef-Tryll
// This file is part of Tryll Engine and is licensed under the Tryll Engine License; see LICENSE.md shipped with this plugin. By using this file, you accept that License.

#pragma once

#include "CoreMinimal.h"

namespace Tryll::Client
{

/**
 * Canonical absolute path with symlinks/junctions resolved, matching the
 * server's std::filesystem::weakly_canonical(exe_path). The bundled
 * .../Server path is usually a symlink/junction to the dev build, so without
 * resolving it an identity comparison against the server's own canonical
 * exe_path would trip a false "different server" mismatch.
 *
 * Uses GetFinalPathNameByHandle on Windows and realpath on Mac; falls back to
 * the normalized full path otherwise or when the file does not exist.
 *
 * Shared by UTryllSubsystem's post-connect identity check and
 * UTryllEditorSubsystem's known-port reuse probe (editor module — hence API export).
 */
[[nodiscard]] TRYLLCLIENT_API FString CanonicalizeExePath(const FString& InPath);

/**
 * Absolute folder for files the game writes at run time (server logs, saves): the
 * project's Saved folder.
 *
 * A packaged macOS game that is not a Shipping build keeps Saved inside
 * <Game>.app/Contents/UE/<Project>/, and writing there breaks the app's code signature
 * and fails on a read-only (translocated) copy. In that case this returns
 * ~/Library/Application Support/Epic/<Project>/Saved, the folder a Shipping build
 * already uses. Every other platform and the editor get the plain Saved folder.
 */
[[nodiscard]] TRYLLCLIENT_API FString WritableSavedDir();

} // namespace Tryll::Client
