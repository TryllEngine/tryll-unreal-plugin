// Copyright (c) 2026 Tryll. All Rights Reserved.
// SPDX-License-Identifier: LicenseRef-Tryll
// This file is part of Tryll Engine and is licensed under the Tryll Engine License; see LICENSE.md shipped with this plugin. By using this file, you accept that License.

#pragma once

#include "CoreMinimal.h"
#include "Runtime/Launch/Resources/Version.h"

TRYLLMETAHUMANLIPSYNC_API DECLARE_LOG_CATEGORY_EXTERN(LogTryllMetaHumanLipSync, Log, All);

// UE 5.8 replaced Epic's realtime speech-to-animation model. 5.7 ships solar-1-2700 in
// MetaHumanCoreTech; 5.8 removed it and ships xsada_face_base v2 in the StreamingADA plugin,
// which takes three more state tensors (see TryllMetaHumanLipSyncSolver.cpp). Set Up copies
// whichever model the engine has, under its own name. Keep the 5.8 asset name in step with
// TryllMetaHumanLipSync.Build.cs (CheckProjectModelIsSetUp).
#if ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 8)
#define TRYLL_LIPSYNC_STREAMING_MODEL 1
#else
#define TRYLL_LIPSYNC_STREAMING_MODEL 0
#endif

namespace TryllMetaHumanLipSync
{
#if TRYLL_LIPSYNC_STREAMING_MODEL
inline const TCHAR* const ModelPackagePath = TEXT("/Game/TryllMetaHumanLipSync/xsada_face_base_fp32_v2_0_0");
inline const TCHAR* const ModelObjectPath = TEXT("/Game/TryllMetaHumanLipSync/xsada_face_base_fp32_v2_0_0.xsada_face_base_fp32_v2_0_0");
inline const TCHAR* const EngineModelObjectPath = TEXT("/StreamingADA/xsada_face_base_fp32_v2_0_0.xsada_face_base_fp32_v2_0_0");
#else
inline const TCHAR* const ModelPackagePath = TEXT("/Game/TryllMetaHumanLipSync/solar-1-2700_blend-0v65");
inline const TCHAR* const ModelObjectPath = TEXT("/Game/TryllMetaHumanLipSync/solar-1-2700_blend-0v65.solar-1-2700_blend-0v65");
inline const TCHAR* const EngineModelObjectPath = TEXT("/MetaHumanCoreTech/RealtimeAudio/solar-1-2700_blend-0v65.solar-1-2700_blend-0v65");
#endif
inline const TCHAR* const CpuRuntimeName = TEXT("NNERuntimeORTCpu");
inline const TCHAR* const FaceAnimBlueprintPackagePath = TEXT("/TryllMetaHumanLipSync/ABP_TryllMetaHumanLipSyncFace");
inline const TCHAR* const FaceAnimBlueprintClassPath = TEXT("/TryllMetaHumanLipSync/ABP_TryllMetaHumanLipSyncFace.ABP_TryllMetaHumanLipSyncFace_C");
}
