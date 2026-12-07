// Copyright (c) 2026 Tryll. All Rights Reserved.
// SPDX-License-Identifier: LicenseRef-Tryll
// This file is part of Tryll Engine and is licensed under the Tryll Engine License; see LICENSE.md shipped with this plugin. By using this file, you accept that License.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "TryllIntentClassification.generated.h"

/**
 * Embedding ClassifyIntent payload (event_type="intent_classified").
 */
USTRUCT(BlueprintType)
struct TRYLLCLIENT_API FTryllIntentClassification
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	FString NodeName;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	FString Intent;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	FString RecordId;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	int64 RecordIndex = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	float Distance = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	FString NotFoundReason;

	/** "found", "unsure" or "not_found". Derived from NotFoundReason when an older server omits it. */
	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	FString Status;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	FString RunnerUpIntent;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	bool bHasRunnerUp = false;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	float RunnerUpDistance = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	bool bHasMargin = false;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	float Margin = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	FString PolicyClass;

	/** LinearHead match mode only: the winner's probability. */
	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	bool bHasProbability = false;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	float Probability = 0.f;

	/** LinearHead match mode only: the runner-up's probability. */
	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	bool bHasRunnerUpProbability = false;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	float RunnerUpProbability = 0.f;

	bool Accepted() const { return NotFoundReason.IsEmpty(); }
	bool Unsure() const { return Status == TEXT("unsure"); }
};

USTRUCT(BlueprintType)
struct TRYLLCLIENT_API FTryllIntentLlmLabelProb
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	FString Label;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	float Prob = 0.f;
};

/**
 * ClassifyIntentLLM payload (event_type="intent_llm_classified").
 */
USTRUCT(BlueprintType)
struct TRYLLCLIENT_API FTryllIntentLlmClassification
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	FString NodeName;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	FString Intent;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	float TopProb = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	float SecondProb = 0.f;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	FString NotFoundReason;

	UPROPERTY(BlueprintReadOnly, Category = "Tryll|Intent")
	TArray<FTryllIntentLlmLabelProb> LabelProbs;

	bool Accepted() const { return NotFoundReason.IsEmpty(); }
};

UCLASS()
class TRYLLCLIENT_API UTryllIntentClassificationLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Tryll|Intent", meta = (DisplayName = "Accepted"))
	static bool Accepted(const FTryllIntentClassification& Classification)
	{
		return Classification.Accepted();
	}

	UFUNCTION(BlueprintPure, Category = "Tryll|Intent", meta = (DisplayName = "LLM Accepted"))
	static bool LlmAccepted(const FTryllIntentLlmClassification& Classification)
	{
		return Classification.Accepted();
	}
};
