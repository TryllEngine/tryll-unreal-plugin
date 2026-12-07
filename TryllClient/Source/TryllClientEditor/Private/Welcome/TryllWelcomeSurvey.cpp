// Copyright (c) 2026 Tryll. All Rights Reserved.
// SPDX-License-Identifier: LicenseRef-Tryll
// This file is part of Tryll Engine and is licensed under the Tryll Engine License; see LICENSE.md shipped with this plugin. By using this file, you accept that License.

#include "Welcome/TryllWelcomeSurvey.h"

#include "Welcome/TryllCommunityWidgets.h"
#include "Welcome/TryllInstallEvent.h"
#include "TryllEditorUiContract.h"
#include "TryllLicence.h"
#include "TryllManagedServerProcess.h"

#include "HAL/PlatformMisc.h"
#include "Misc/App.h"
#include "Misc/DateTime.h"

const TCHAR* const FTryllWelcomeSurvey::Answered = TEXT("answered");
const TCHAR* const FTryllWelcomeSurvey::Skipped = TEXT("skipped");

TOptional<bool> FTryllWelcomeSurvey::DebugBatchRunForTests;

const TArray<FTryllWelcomeSurvey::FSource>& FTryllWelcomeSurvey::Sources()
{
	// Display order. The ids are the values sent; never rename one.
	static const TArray<FSource> Table = {
		{ TEXT("email"), FTryllEditorUiContract::WelcomeSurveySourceEmail },
		{ TEXT("search_engine"), FTryllEditorUiContract::WelcomeSurveySourceSearchEngine },
		{ TEXT("ai_assistant"), FTryllEditorUiContract::WelcomeSurveySourceAiAssistant },
		{ TEXT("reddit"), FTryllEditorUiContract::WelcomeSurveySourceReddit },
		{ TEXT("linkedin"), FTryllEditorUiContract::WelcomeSurveySourceLinkedin },
		{ TEXT("youtube"), FTryllEditorUiContract::WelcomeSurveySourceYoutube },
		{ TEXT("discord"), FTryllEditorUiContract::WelcomeSurveySourceDiscord },
		{ TEXT("colleague"), FTryllEditorUiContract::WelcomeSurveySourceColleague },
		{ TEXT("event"), FTryllEditorUiContract::WelcomeSurveySourceEvent },
		{ TEXT("tryll_colony"), FTryllEditorUiContract::WelcomeSurveySourceTryllColony },
		{ TEXT("other"), FTryllEditorUiContract::WelcomeSurveySourceOther },
	};
	return Table;
}

bool FTryllWelcomeSurvey::IsKnownSource(const FString& Id)
{
	for (const FSource& Source : Sources())
	{
		if (Id.Equals(Source.Id, ESearchCase::CaseSensitive))
		{
			return true;
		}
	}
	return false;
}

FString FTryllWelcomeSurvey::GetState()
{
	return FTryllLicence::GetWelcomeSurvey();
}

bool FTryllWelcomeSurvey::IsDone()
{
	return !GetState().IsEmpty();
}

bool FTryllWelcomeSurvey::ShouldShow(bool bLicenceAccepted, const FString& State)
{
	return bLicenceAccepted && State.IsEmpty();
}

bool FTryllWelcomeSurvey::ShouldSend(bool bBatchRun, const FString& ServerModeEnv)
{
	// Same reading of TRYLL_SERVER_MODE as the server launch (trimmed, any case).
	return !bBatchRun
		&& FTryllManagedServerProcess::NormalizeLaunchMode(ServerModeEnv) != FTryllManagedServerProcess::TryllDevMode;
}

bool FTryllWelcomeSurvey::IsBatchRun()
{
	if (DebugBatchRunForTests.IsSet())
	{
		return DebugBatchRunForTests.GetValue();
	}
	return FTryllManagedServerProcess::IsNonInteractiveRun() || !FApp::CanEverRender();
}

bool FTryllWelcomeSurvey::Answer(const FString& SourceId)
{
	if (!IsKnownSource(SourceId))
	{
		return false;
	}
	// Saved before the send: asked once, one try, never a retry.
	FTryllLicence::SetWelcomeSurvey(Answered);
	const FString ServerMode = FPlatformMisc::GetEnvironmentVariable(FTryllManagedServerProcess::ServerModeEnvVar);
	if (!ShouldSend(IsBatchRun(), ServerMode))
	{
		return true;
	}
	// Tests flip the in-memory store; without a recording sender they never post.
	if (FTryllLicence::IsUsingInMemoryStoreForTests() && !FTryllInstallEvent::DebugSenderForTests)
	{
		return true;
	}
	FTryllInstallEvent::Send(FTryllInstallEvent::BuildSurveyBody(SourceId, FTryllLicence::GetInstallId(),
		TryllCommunityWidgets::ClientVersion(), FTryllInstallEvent::CurrentEngineVersion(), FDateTime::UtcNow()));
	return true;
}

void FTryllWelcomeSurvey::Skip()
{
	FTryllLicence::SetWelcomeSurvey(Skipped);
}
