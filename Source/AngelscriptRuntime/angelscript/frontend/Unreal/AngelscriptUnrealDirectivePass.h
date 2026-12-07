#pragma once

#include "CoreMinimal.h"
#include "Containers/Utf8String.h"
#include "Core/AngelscriptDescriptors.h"

namespace UE::Angelscript::Frontend
{
	struct FAngelscriptUnrealDirectiveDiagnostic
	{
		int32 LineNumber = 1;
		FString Message;
		bool bIsError = true;
	};

	struct FAngelscriptUnrealConditionalSpan
	{
		int32 StartTChar = 0;
		int32 EndTChar = 0;
		bool bIsEditorOnly = false;
		bool bIsDeclaredEnabledFlag = false;
	};

	struct FAngelscriptUnrealUsageRestriction
	{
		bool bIsAllow = false;
		FString Pattern;
	};

	struct FAngelscriptUnrealDirectivePassResult
	{
		bool bSucceeded = true;
		FString ActiveCode;
		TArray<FAngelscriptUnrealUsageRestriction> UsageRestrictions;
		TArray<TPair<int32, int32>> EditorOnlyBlockLines;
		TArray<FAngelscriptUnrealConditionalSpan> ActiveConditionalSpans;
		TArray<FAngelscriptUnrealDirectiveDiagnostic> Diagnostics;

		void EvaluateMacroConditionals(
			int32 MacroOffsetTChar,
			int32 ClassStartOffsetTChar,
			bool& OutIsEditorOnly,
			bool& OutHasDisallowedCondition) const
		{
			OutIsEditorOnly = false;
			OutHasDisallowedCondition = false;
			for (const FAngelscriptUnrealConditionalSpan& Span : ActiveConditionalSpans)
			{
				if (MacroOffsetTChar >= Span.StartTChar && MacroOffsetTChar < Span.EndTChar)
				{
					if (Span.bIsEditorOnly)
					{
						OutIsEditorOnly = true;
					}
					if (Span.StartTChar >= ClassStartOffsetTChar && !Span.bIsEditorOnly && !Span.bIsDeclaredEnabledFlag)
					{
						OutHasDisallowedCondition = true;
					}
				}
			}
		}
	};

	/**
	 * Runs AngelscriptCore's asCTokenizer + asCPreprocessor (asCDirectiveTree) directly over UTF-8 bytes.
	 * Avoids UTF-16 -> UTF-8 round-trip transcoding; fast-paths files with no '#' directive byte.
	 */
	ANGELSCRIPTRUNTIME_API FAngelscriptUnrealDirectivePassResult RunUnrealDirectivePassUtf8(
		FUtf8String&& RawCodeUtf8,
		const FString& LogicalSourceKey,
		const TMap<FString, bool>& PreprocessorFlags);

	/** Compatibility overload accepting UTF-16 FString. */
	ANGELSCRIPTRUNTIME_API FAngelscriptUnrealDirectivePassResult RunUnrealDirectivePass(
		const FString& RawCode,
		const FString& LogicalSourceKey,
		const TMap<FString, bool>& PreprocessorFlags);
}
