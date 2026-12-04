#pragma once

#include "CoreMinimal.h"

#include "Artifacts/AngelscriptFunctionRoute.h"
#include "StaticJIT/AngelscriptJITLibraryRegistry.h"
#include "StaticJIT/AngelscriptJITReferenceResolver.h"

enum class EAngelscriptJITRequiredEntryPoints : uint8
{
	None = 0,
	VM = 1u << 0,
	Raw = 1u << 1,
	Parms = 1u << 2,
};
ENUM_CLASS_FLAGS(EAngelscriptJITRequiredEntryPoints)

struct ANGELSCRIPTRUNTIME_API FAngelscriptJITFunctionMatchInput
{
	FAngelscriptStableModuleKey ModuleKey;
	FAngelscriptFunctionArtifactIdentity Identity;
	FAngelscriptHash256 EntryAbiHash;
	FAngelscriptHash256 NativeEnvironmentFingerprint;
	FAngelscriptHash256 CurrentArtifactSetDigest;
	EAngelscriptJITRequiredEntryPoints RequiredEntryPoints =
		EAngelscriptJITRequiredEntryPoints::VM;
	TSharedPtr<const FAngelscriptFunctionRouteSnapshot,
		ESPMode::ThreadSafe> CurrentRoutes;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptJITArtifactMatchCandidate
{
	FAngelscriptJITLibraryId ProviderId;
	FAngelscriptJITLibraryGeneration ProviderGeneration;
	int32 EntryIndex = INDEX_NONE;
	EAngelscriptArtifactMatchResult Result =
		EAngelscriptArtifactMatchResult::MissingProviderEntry;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptJITArtifactSelection
{
	TSharedPtr<const FAngelscriptJITLibraryCatalog,
		ESPMode::ThreadSafe> Provider;
	int32 EntryIndex = INDEX_NONE;
	TSharedPtr<const FAngelscriptJITResolvedReferenceTable,
		ESPMode::ThreadSafe> ReferenceTable;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptJITFunctionMatchResult
{
	EAngelscriptArtifactMatchResult Result =
		EAngelscriptArtifactMatchResult::MissingProviderEntry;
	TOptional<FAngelscriptJITArtifactSelection> Selection;
	TArray<FAngelscriptJITArtifactMatchCandidate> Candidates;
};

class ANGELSCRIPTRUNTIME_API FAngelscriptJITLibraryMatcher
{
public:
	static FAngelscriptJITFunctionMatchResult Match(
		const FAngelscriptJITLibraryRegistrySnapshot& Providers,
		const FAngelscriptJITFunctionMatchInput& Input,
		const IAngelscriptJITReferenceResolver& ReferenceResolver);

	/**
	 * Prefer the complete entry shape, but accept an explicitly supplied safe
	 * fallback shape when no exact preferred Provider exists. Structural
	 * ambiguity is never hidden by the fallback attempt.
	 */
	static FAngelscriptJITFunctionMatchResult MatchPreferredThenFallback(
		const FAngelscriptJITLibraryRegistrySnapshot& Providers,
		const FAngelscriptJITFunctionMatchInput& PreferredInput,
		const FAngelscriptJITFunctionMatchInput& FallbackInput,
		const IAngelscriptJITReferenceResolver& ReferenceResolver);
};
