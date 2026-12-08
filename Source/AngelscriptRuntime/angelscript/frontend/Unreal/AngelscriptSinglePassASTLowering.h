#pragma once

#include "CoreMinimal.h"

#include "AngelscriptSource.h"
#include "AngelscriptSourceProvider.h"
#include "frontend/Unreal/AngelscriptFrontendContext.h"

class asCBuilder;

/** Input descriptor for constructing a raw UTF-8 module shell without text preprocessing. */
struct ANGELSCRIPTRUNTIME_API FAngelscriptRawModuleBuildInput
{
	const FAngelscriptSource* Source = nullptr;
	bool bTreatAsDeleted = false;
};

/**
 * Pairs a host module descriptor with its Core frontend builder (at DeclarationsCollected)
 * for single-pass AST descriptor projection and synthetic declaration emission.
 */
struct ANGELSCRIPTRUNTIME_API FAngelscriptSinglePassModuleUnit
{
	FAngelscriptModuleDesc* Module = nullptr;
	asCBuilder* Builder = nullptr;
	FString RelativeFilename;
	FString AbsoluteFilename;
};

/**
 * Single-pass AST lowering and UE reflection descriptor projection over AngelscriptCore's
 * DeclarationsCollected AST, asCDirectiveTree, and asCSourceManager without text chunking
 * or source rewriting.
 */
class ANGELSCRIPTRUNTIME_API FAngelscriptSinglePassASTLowering
{
public:
	/** Convert a script relative filename to its canonical AngelScript module name. */
	static FString FilenameToModuleName(const FString& Filename);

	/**
	 * Loads raw UTF-8 source text (unless already populated or marked deleted) through SourceProvider
	 * and builds raw FAngelscriptModuleDesc shells with bNeedsSinglePassLowering = true.
	 */
	static bool BuildRawModuleShells(
		TConstArrayView<FAngelscriptRawModuleBuildInput> Inputs,
		IAngelscriptSourceProvider* SourceProvider,
		TArray<TSharedRef<FAngelscriptModuleDesc>>& OutModules,
		FString& OutError,
		const FAngelscriptPreprocessorContext* OptionalDiagnosticContext = nullptr);

	/** Returns the deterministically sorted list of enabled preprocessor flag names */
	static TArray<FString> BuildPreprocessorFlags(const FAngelscriptPreprocessorContext& Context);

	/** Returns the full preprocessor flag map for asSBuilderOptions::PreprocessorFlags */
	static TMap<FString, bool> BuildPreprocessorFlagMap(const FAngelscriptPreprocessorContext& Context);

	/**
	 * Projects UE descriptors (UCLASS/USTRUCT/UENUM/UPROPERTY/UFUNCTION/UMETA/UPARAM/default/directives)
	 * across a batch of DeclarationsCollected units and synthesizes companion AST declarations in place.
	 */
	static bool LowerAndProjectBatch(
		const FAngelscriptPreprocessorContext& Context,
		FAngelscriptEngine* Engine,
		TArrayView<FAngelscriptSinglePassModuleUnit> Units,
		FString& OutError,
		FString* OutFailureFilename = nullptr);
};
