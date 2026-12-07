// Copyright (c) 2026 Tryll. All Rights Reserved.
// SPDX-License-Identifier: LicenseRef-Tryll
// This file is part of Tryll Engine and is licensed under the Tryll Engine License; see LICENSE.md shipped with this plugin. By using this file, you accept that License.

#pragma once

#include "CoreMinimal.h"

namespace TryllClientIdentity
{

/// The Unreal plugin. Not the process that started the server.
inline const TCHAR* Runtime()
{
	return TEXT("unreal");
}

/// OS this module is compiled for. Editor builds report the host OS.
/// Packaged Android, iOS, and tvOS builds report that device OS.
inline const TCHAR* Platform()
{
#if PLATFORM_WINDOWS
	return TEXT("windows");
#elif PLATFORM_MAC
	return TEXT("macos");
#elif PLATFORM_ANDROID
	return TEXT("android");
#elif PLATFORM_TVOS
	return TEXT("tvos");
#elif PLATFORM_IOS
	return TEXT("ios");
#elif PLATFORM_LINUX
	return TEXT("linux");
#else
	return TEXT("other");
#endif
}

} // namespace TryllClientIdentity
