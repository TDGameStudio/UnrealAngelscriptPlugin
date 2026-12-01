#pragma once

#include "CoreMinimal.h"
#include "Core/AngelscriptDescriptors.h"

namespace UE::Angelscript::Frontend
{
	struct FProcessedSourceEdit
	{
		int32 OldStart = 0;
		int32 OldEnd = 0;
		int32 NewStart = 0;
		int32 NewEnd = 0;
	};

	ANGELSCRIPTRUNTIME_API void RemapProvenanceRanges(
		TArray<FAngelscriptProcessedSourceProvenanceRange>& Ranges,
		const TArray<FProcessedSourceEdit>& Edits);

	ANGELSCRIPTRUNTIME_API void RemapProvenanceAfterProcessedCodeRewrite(
		const FString& OldProcessedCode,
		const FString& NewProcessedCode,
		TArray<FAngelscriptProcessedSourceProvenanceRange>& Ranges);

	ANGELSCRIPTRUNTIME_API void AddGeneratedProvenanceRange(
		TArray<FAngelscriptProcessedSourceProvenanceRange>& Ranges,
		int32 ProcessedOffset,
		int32 ProcessedLength,
		EAngelscriptGeneratedSourceKind Kind,
		const FString& GeneratorName,
		const FAngelscriptSourceProvenanceAnchor* AuthoredAnchor = nullptr);

	/**
	 * Token-driven range-based for lowering using AngelscriptCore's asCTokenizer.
	 * Replaces brittle regex scanning; strings and comments can never trigger false rewrites.
	 */
	ANGELSCRIPTRUNTIME_API void LowerRangeBasedForTokens(
		FString& ProcessedCode,
		TArray<FAngelscriptProcessedSourceProvenanceRange>& ProcessedSourceProvenance);

	/**
	 * Token-driven literal asset (`asset <Name> of <Type>`) lowering using AngelscriptCore's asCTokenizer.
	 * Operates strictly at file/namespace scope, populates LiteralAssetFunctions & PostInitFunctions,
	 * and records authored provenance anchors.
	 */
	ANGELSCRIPTRUNTIME_API void LowerLiteralAssetTokens(
		FString& ProcessedCode,
		const FString& RawCode,
		const FString& SourceSectionName,
		TArray<FAngelscriptProcessedSourceProvenanceRange>& ProcessedSourceProvenance,
		const TMap<FString, TSharedPtr<FAngelscriptClassDesc>>& KnownClasses,
		FAngelscriptModuleDesc& OutModule);
}
