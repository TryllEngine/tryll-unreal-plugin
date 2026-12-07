// Copyright (c) 2026 Tryll. All Rights Reserved.
// SPDX-License-Identifier: LicenseRef-Tryll
// This file is part of Tryll Engine and is licensed under the Tryll Engine License; see LICENSE.md shipped with this plugin. By using this file, you accept that License.

#include "Modules/ModuleManager.h"
#include "TryllMetaHumanLipSyncPaths.h"
#if TRYLL_LIPSYNC_STREAMING_MODEL
#include "UObject/CoreRedirects.h"
#endif

DEFINE_LOG_CATEGORY(LogTryllMetaHumanLipSync);

class FTryllMetaHumanLipSyncModule : public FDefaultModuleImpl
{
public:
	virtual void StartupModule() override
	{
#if TRYLL_LIPSYNC_STREAMING_MODEL
		// UE 5.8 moved EAudioDrivenAnimationMood from MetaHumanCoreTech to SpeechAnimationSolver
		// and ships no redirect, so Blueprints saved in 5.7 with a mood variable, pin or struct
		// member lose the type. Registered here, before content loads.
		TArray<FCoreRedirect> Redirects;
		Redirects.Emplace(ECoreRedirectFlags::Type_Enum,
			TEXT("/Script/MetaHumanCoreTech.EAudioDrivenAnimationMood"),
			TEXT("/Script/SpeechAnimationSolver.EAudioDrivenAnimationMood"));
		FCoreRedirects::AddRedirectList(Redirects, TEXT("TryllMetaHumanLipSync"));
#endif
	}
};

IMPLEMENT_MODULE(FTryllMetaHumanLipSyncModule, TryllMetaHumanLipSync)
