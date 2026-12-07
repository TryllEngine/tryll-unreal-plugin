// Copyright (c) 2026 Tryll. All Rights Reserved.
// SPDX-License-Identifier: LicenseRef-Tryll
// This file is part of Tryll Engine and is licensed under the Tryll Engine License; see LICENSE.md shipped with this plugin. By using this file, you accept that License.

// AUTO-GENERATED — do not edit by hand.
// Source of truth: tryll/schema/nodes.fbs  +  tools/codegen/templates/unreal_node.h.j2
// See: docs/dev/codegen.md
#pragma once



#include "CoreMinimal.h"
#include "CodegenFingerprint.gen.h"

#include <string_view>
#include "TryllClassifyIntentClassThreshold.generated.h"

namespace {
static_assert(
    std::string_view("5dafbcb50908") == std::string_view(::Tryll::Generated::kCodegenFingerprint),
    "Tryll codegen inconsistent: this file was generated against a different fingerprint than "
    "CodegenFingerprint.gen.h. You likely ran a partial codegen subcommand. "
    "Run cmake --build in tryll/ or tryll_codegen.py all.");
using _TryllFpCheck_TryllClassifyIntentClassThreshold = void;
}

/**
 * One class in ClassifyIntent's per-class threshold table.
 */
USTRUCT(BlueprintType)
struct TRYLLCLIENT_API FTryllClassifyIntentClassThreshold
{
    GENERATED_BODY()

    /** Class name, as written in the metadata field named by Class Field. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite)
    FString Name;

    /** Max cosine distance for this class (0 = identical, 2 = opposite). */
    UPROPERTY(EditAnywhere, BlueprintReadWrite,
              meta=(ClampMin="0.0", ClampMax="2.0", UIMin="0.0", UIMax="2.0"))
    float Threshold = 0.25f;

    /** How far the runner-up must trail. 0 = a near-tie still counts as Found. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite,
              meta=(ClampMin="0.0", ClampMax="2.0", UIMin="0.0", UIMax="2.0"))
    float Margin = 0.0f;

    /** LinearHead only: how far the runner-up's probability must trail for this class. Negative = the node's Probability Margin. 0 = a near-tie still counts as Found. */
    UPROPERTY(EditAnywhere, BlueprintReadWrite,
              meta=(ClampMin="-1.0", ClampMax="1.0", UIMin="-1.0", UIMax="1.0"))
    float ProbabilityMargin = -1.0f;

};
