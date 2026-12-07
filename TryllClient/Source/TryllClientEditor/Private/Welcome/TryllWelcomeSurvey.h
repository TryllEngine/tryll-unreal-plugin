// Copyright (c) 2026 Tryll. All Rights Reserved.
// SPDX-License-Identifier: LicenseRef-Tryll
// This file is part of Tryll Engine and is licensed under the Tryll Engine License; see LICENSE.md shipped with this plugin. By using this file, you accept that License.

#pragma once

#include "CoreMinimal.h"

/**
 * The Welcome tab's one optional question: "Where did you hear about Tryll Engine?".
 * Single choice from a fixed list. Asked once per person per computer: the answer
 * state lives in the licence store (FTryllLicence::GetWelcomeSurvey, key WelcomeSurvey),
 * so it follows the person across projects and plugin updates. An answer goes out
 * once as the tryll.welcome.survey event (FTryllInstallEvent::BuildSurveyBody), fire
 * and forget; Skip sends nothing. Never blocks the licence or the server.
 * Same ids and rules as Unity's and Godot's Welcome survey. Game thread.
 */
struct TRYLLCLIENTEDITOR_API FTryllWelcomeSurvey
{
	/** Stored states. Empty means not asked yet. */
	static const TCHAR* const Answered;
	static const TCHAR* const Skipped;

	struct FSource
	{
		/** Stable value sent to PostHog. */
		const TCHAR* Id;
		/** FTryllEditorUiContract::WelcomeSurveySource<Id> (copy key welcome_survey_source_<id>). */
		const TCHAR* Label;
	};

	/** The sources in display order. The one place that lists the ids. */
	static const TArray<FSource>& Sources();

	/** True when Id is one of Sources(). */
	static bool IsKnownSource(const FString& Id);

	/** The stored state: Answered, Skipped or empty. */
	static FString GetState();

	/** True once the person answered or skipped on this computer. */
	static bool IsDone();

	/** The card shows when the licence is accepted and the state is empty. Pure, for tests. */
	static bool ShouldShow(bool bLicenceAccepted, const FString& State);

	/** False in batch / headless runs and when TRYLL_SERVER_MODE is tryll-dev. Pure, for tests. */
	static bool ShouldSend(bool bBatchRun, const FString& ServerModeEnv);

	/** A commandlet, -unattended, an automation test, or no renderer. */
	static bool IsBatchRun();

	/**
	 * Saves Answered and sends the event unless ShouldSend says no. False (and nothing
	 * saved) for an unknown id. Returns true when the answer was saved.
	 */
	static bool Answer(const FString& SourceId);

	/** Saves Skipped. Sends nothing. */
	static void Skip();

	/** Test seam: true or false instead of IsBatchRun(); unset for the real check. */
	static TOptional<bool> DebugBatchRunForTests;
};
