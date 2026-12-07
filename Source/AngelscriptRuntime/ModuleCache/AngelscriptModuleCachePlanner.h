#pragma once

#include "CoreMinimal.h"
#include "Core/AngelscriptDescriptors.h"
#include "Core/AngelscriptSource.h"
#include "ModuleCache/AngelscriptModuleCacheStore.h"
#include "ModuleCache/AngelscriptModuleCacheTypes.h"

class asCByteCodeImage;
class asCDefinitions;
struct asSByteCodeRequirement;

namespace UE::Angelscript::ModuleCache
{
	struct ANGELSCRIPTRUNTIME_API FModuleSourceGroup
	{
		FString ModuleName;
		TArray<int32> SourceIndices;
		TArray<FSourceFileHashEntry> SourceFileHashes;
	};

	struct ANGELSCRIPTRUNTIME_API FPreDecodedModuleArtifact
	{
		FString ModuleName;
		bool bFromOverlay = false;
		bool bValid = false;
		FModuleCacheArtifact Artifact;
		TSharedPtr<FAngelscriptModuleDesc> ModuleDesc;
		TUniquePtr<asCByteCodeImage> ByteCode;
	};

	struct ANGELSCRIPTRUNTIME_API FStaticCachePlan
	{
		/** Modules whose own .as source hashes differ from cache or are absent from cache. */
		TSet<FString> DirectMissModules;

		/** Modules present in cached index that no longer exist in current sources. */
		TSet<FString> DeletedModules;

		/** Modules present in current sources that were not in cached index. */
		TSet<FString> AddedModules;

		/** Top-level symbol names removed because their owning module was deleted. */
		TSet<FString> DeletedTopLevelNames;

		/** Cached modules whose source hashes match and have no direct/transitive dependency on DirectMiss/Deleted. */
		TSet<FString> CleanCandidateHits;

		/** Cached modules whose source hashes match but depend (directly or transitively) on a DirectMiss module (eligible for early cutoff). */
		TSet<FString> EarlyCutoffCandidates;

		/** Topological waves covering all current modules (based on cached dependency edges; cycles fall back to miss). */
		TArray<TArray<FString>> TopologicalWaves;

		bool IsFullCacheHit() const
		{
			return DirectMissModules.IsEmpty() && DeletedModules.IsEmpty() && AddedModules.IsEmpty();
		}
	};

	class ANGELSCRIPTRUNTIME_API FModuleCachePlanner
	{
	public:
		/** Group discovered sources by ModuleName with deterministic relative-path ordering, SHA-256 hashes, and optional file stat metadata. */
		static TMap<FString, FModuleSourceGroup> GroupSourcesByModule(
			const TArray<FAngelscriptSource>& Sources,
			const TMap<FString, FAngelscriptHash256>& SourceHashes,
			const TMap<FString, TPair<int64, int64>>* SourceFileStats = nullptr);

		/** Compare current module's source file list and SHA-256 hashes against a cached header. */
		static bool DoesSourceMatchHeader(
			const FModuleSourceGroup& Group,
			const FModuleCacheHeader& Header);

		/** Multiset symmetric difference of exported top-level symbol names (catches added/removed overloads too). */
		static TSet<FString> ComputeDeltaTopLevelNames(
			const TArray<FString>& OldNames,
			const TArray<FString>& NewNames);

		/** Returns true if any changed top-level name collides with a name referenced or declared by ConsumerHeader. */
		static bool HasNameShadowingRisk(
			const FModuleCacheHeader& ConsumerHeader,
			const TSet<FString>& DeltaTopLevelNames);

		/** Compute static initial hit/miss classification and topological waves from cached index + current sources. */
		static FStaticCachePlan PlanStatic(
			const TMap<FString, FModuleSourceGroup>& CurrentModules,
			const FModuleCacheIndex& CachedIndex);

		/**
		 * Evaluate fine-grained early cutoff for a cached candidate module once its upstream waves have resolved.
		 * Returns true if the module can safely reuse its cached artifact without recompiling.
		 */
		static bool CanModuleEarlyCutoff(
			const FModuleCacheHeader& ConsumerHeader,
			const TMap<FString, FModuleCacheHeader>& RecompiledHeaders,
			const TSet<FString>& DeletedModules,
			const TSet<FString>& AccumulatedDeltaTopLevelNames);

		/**
		 * Parallel read + FModuleDescCodec::Decode + asCByteCodeImageCodec::Decode + asCByteCodeVerifier::Verify
		 * for a batch of candidate hit modules (respects FAngelscriptThreadingPolicy).
		 */
		static void PreDecodeAndVerifyParallel(
			const FModuleCacheStore& Store,
			const TArray<FString>& ModuleNames,
			TMap<FString, FPreDecodedModuleArtifact>& OutDecoded,
			double& OutElapsedMs);

		/**
		 * Build a complete FModuleCacheArtifact from a freshly compiled module's descriptors, definitions, and bytecode image.
		 * Must be called BEFORE asCDefinitions::TakeEmittedByteCode().
		 */
		static bool BuildModuleCacheArtifact(
			const FCompatFingerprint& Compat,
			const FModuleSourceGroup& SourceGroup,
			const FAngelscriptModuleDesc& ModuleDesc,
			const asCDefinitions& Definitions,
			const asCByteCodeImage& ByteCode,
			const TMap<FString, const asCDefinitions*>& AllScriptDefsByModuleName,
			const TMap<FString, FModuleCacheHeader>& UpstreamHeadersByModuleName,
			FModuleCacheArtifact& OutArtifact);

		/**
		 * Build a complete FModuleCacheArtifact using pre-encoded bytecode bytes and requirements captured before TakeEmittedByteCode().
		 */
		static bool BuildModuleCacheArtifactFromCapturedByteCode(
			const FCompatFingerprint& Compat,
			const FModuleSourceGroup& SourceGroup,
			const FAngelscriptModuleDesc& ModuleDesc,
			const asCDefinitions& Definitions,
			TArray<uint8>&& CapturedByteCodeBytes,
			TConstArrayView<asSByteCodeRequirement> ByteCodeRequirements,
			const TMap<FString, const asCDefinitions*>& AllScriptDefsByModuleName,
			const TMap<FString, FModuleCacheHeader>& UpstreamHeadersByModuleName,
			FModuleCacheArtifact& OutArtifact);

		/**
		 * Build only an in-memory FModuleCacheHeader (interface hash, exported symbol contracts,
		 * resolved dependencies, symbol requirements, referenced names) without serializing
		 * ModuleDesc/Definitions/ByteCode payloads. Used by FAngelscriptModuleDependencyIndex
		 * regardless of whether disk ModuleCache is enabled.
		 */
		static bool BuildModuleHeader(
			const FCompatFingerprint& Compat,
			const FModuleSourceGroup& SourceGroup,
			const FAngelscriptModuleDesc& ModuleDesc,
			const asCDefinitions& Definitions,
			TConstArrayView<asSByteCodeRequirement> ByteCodeRequirements,
			const TMap<FString, const asCDefinitions*>& AllScriptDefsByModuleName,
			const TMap<FString, FModuleCacheHeader>& UpstreamHeadersByModuleName,
			FModuleCacheHeader& OutHeader);
	};
}
