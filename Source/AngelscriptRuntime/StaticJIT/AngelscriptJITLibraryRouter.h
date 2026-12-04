#pragma once

#include "CoreMinimal.h"

#include "Artifacts/AngelscriptFunctionRoute.h"
#include "StaticJIT/AngelscriptJITGeneration.h"
#include "StaticJIT/AngelscriptJITLibrary.h"

struct FAngelscriptEngine;
struct FAngelscriptEngineConfig;

enum class EAngelscriptJITLibraryRouteRefreshCode : uint8
{
	Applied = 0,
	NoRoutes,
	InvalidEngine,
	MissingStaticJITCompiler,
	MissingRouteSnapshot,
	MissingProviderSnapshot,
	ReferenceResolutionUnavailable,
	RoutePublicationFailed,
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptJITLibraryRouteRecord
{
	FAngelscriptStableModuleKey ModuleKey;
	FAngelscriptStableFunctionKey FunctionKey;
	FAngelscriptJITLibraryId ProviderId;
	FAngelscriptJITLibraryGeneration ProviderGeneration;
	EAngelscriptArtifactMatchResult MatchResult =
		EAngelscriptArtifactMatchResult::MissingProviderEntry;
	bool bBindingPublished = false;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptJITLibraryRouteRefreshResult
{
	EAngelscriptJITLibraryRouteRefreshCode Code =
		EAngelscriptJITLibraryRouteRefreshCode::InvalidEngine;
	EAngelscriptJITTargetProfile TargetProfile =
		EAngelscriptJITTargetProfile::Invalid;
	uint64 ProviderPublicationOrdinal = 0;
	FAngelscriptFunctionRouteGeneration SourceRouteGeneration;
	FAngelscriptFunctionRouteGeneration PublishedRouteGeneration;
	uint32 VerifiedRouteCount = 0;
	uint32 ExactMatchCount = 0;
	uint32 PublishedNativeCount = 0;
	uint32 VmFallbackCount = 0;
	uint32 RequestedReferenceCount = 0;
	uint32 ResolvedReferenceCount = 0;
	double ProviderCatalogSnapshotMs = 0.0;
	double ReferenceDiscoveryMs = 0.0;
	double StableReferenceResolutionMs = 0.0;
	double RouteMatchAndPublicationMs = 0.0;
	double TotalDurationMs = 0.0;
	TArray<FAngelscriptJITLibraryRouteRecord> Routes;
	FString Detail;

	bool IsApplied() const
	{
		return Code == EAngelscriptJITLibraryRouteRefreshCode::Applied
			|| Code == EAngelscriptJITLibraryRouteRefreshCode::NoRoutes;
	}
};

/**
 * Matches copied Provider catalogs against one Engine's authoritative current
 * routes, resolves Engine-local references and publishes complete bindings.
 * The caller must invoke this only after a successful compile/restore safe
 * point; no generated pointer or numeric FunctionId is accepted as identity.
 */
class ANGELSCRIPTRUNTIME_API FAngelscriptJITLibraryRouter
{
public:
	static EAngelscriptJITTargetProfile ResolveTargetProfile(
		const FAngelscriptEngineConfig& Config);

	static FAngelscriptJITLibraryRouteRefreshResult Refresh(
		FAngelscriptEngine& Engine);

	static FAngelscriptJITLibraryRouteRefreshResult Refresh(
		FAngelscriptEngine& Engine,
		EAngelscriptJITTargetProfile TargetProfile);

	/**
	 * Engine-local reverse-index query. Dependents are the currently published
	 * Provider entries that recorded a forward semantic row of this kind/key.
	 */
	static bool CollectSemanticDependents(
		const FAngelscriptEngine& Engine,
		EAngelscriptArtifactSemanticDependencyKind Kind,
		const FAngelscriptHash256& TargetStableKey,
		TArray<FAngelscriptStableFunctionKey>& OutDependents);
};
