#pragma once

#include "CoreMinimal.h"
#include "HAL/CriticalSection.h"
#include "ModuleCache/AngelscriptModuleCacheTypes.h"

class asCDefinitions;

namespace UE::Angelscript::ModuleCache
{
	struct ANGELSCRIPTRUNTIME_API FCompatFingerprintInput
	{
		const asCDefinitions* HostDefinitions = nullptr;
		bool bOptimizeByteCode = false;
		bool bFloatIsFloat64 = true;
		bool bExpandDefaultArrayToTemplate = true;
		bool bIncludeJITInstructions = false;
		TArray<FString> ActivePreprocessorDefines;
	};

	struct ANGELSCRIPTRUNTIME_API FModuleCacheStoreConfig
	{
		FString WritableOverlayRoot;
		FString ReadOnlyCookedBaseRoot;
		FCompatFingerprint Compat;
		bool bAllowWrites = true;
	};

	struct ANGELSCRIPTRUNTIME_API FModuleCacheIndex
	{
		uint32 IndexVersion = CurrentIndexVersion;
		FCompatFingerprint Compat;
		TMap<FString, FModuleCacheHeader> Modules;
	};

	struct FModulePackTocEntry
	{
		FModuleCacheHeader Header;
		uint64 PayloadOffset = 0;
		uint32 PayloadSize = 0;
	};

	struct FModulePackToc
	{
		FCompatFingerprint Compat;
		uint64 HostSnapshotOffset = 0;
		uint32 HostSnapshotSize = 0;
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest HostSnapshotBlake3;
		uint64 FileSize = 0;
		uint64 LivePayloadBytes = 0;
		TMap<FString, FModulePackTocEntry> Entries;
	};

	class ANGELSCRIPTRUNTIME_API FModuleCacheStore
	{
	public:
		/** Fixed single-file pack filename inside each <CompatHash12> directory */
		static constexpr const TCHAR* PackFilename = TEXT("ModuleCache.aspack");

		/** Returns whether module caching is globally enabled (checks -NoAngelscriptCache and as.Cache.Enabled CVar) */
		static bool IsCacheEnabledByGlobalConfig();

		/**
		 * Returns whether strict full-SHA-256 verification is required instead of the (FileSize, MTime) Stat fast-path.
		 * Always true in Shipping, Cook/Commandlet, or when -AngelscriptStrictCacheHash is set;
		 * otherwise honors ExplicitOverride if set, else as.Cache.StrictSourceHash CVar.
		 */
		static bool IsStrictSourceHashMode(TOptional<bool> ExplicitOverride = TOptional<bool>());

		/** Serialize/deserialize a single FModuleCacheHeader (exposed for round-trip unit testing). */
		static bool SerializeHeader(FArchive& Ar, FModuleCacheHeader& Header);

		/** Compute Clang-style Strict Context Hash covering ABI, codecs, options, macros, and Host bindings */
		static FCompatFingerprint ComputeCompatFingerprint(const FCompatFingerprintInput& Input);

		/** Default writable overlay root: <ProjectSavedDir>/AngelscriptCache */
		static FString GetDefaultWritableOverlayRoot();

		/** Default read-only cooked base root: <ProjectContentDir>/ScriptCache */
		static FString GetDefaultCookedBaseRoot();

		explicit FModuleCacheStore(const FModuleCacheStoreConfig& InConfig);

		const FCompatFingerprint& GetCompat() const { return Config.Compat; }
		FString GetOverlayCompatDir() const;
		FString GetCookedBaseCompatDir() const;
		FString GetOverlayPackPath() const;
		FString GetCookedBasePackPath() const;

		/** Load merged TOC headers from overlay ModuleCache.aspack and cooked base ModuleCache.aspack */
		FModuleCacheIndex LoadMergedIndex() const;

		/** Read only the header of a single module (checks overlay first, then cooked base) */
		bool ReadHeader(const FString& ModuleName, FModuleCacheHeader& OutHeader, bool* OutFromOverlay = nullptr) const;

		/** Read and Blake3-verify a full module artifact (checks overlay first, falls back to cooked base) */
		bool ReadArtifact(const FString& ModuleName, FModuleCacheArtifact& OutArtifact, bool* OutFromOverlay = nullptr) const;

		/** Read and Blake3-verify the embedded HostSnapshot bytes (checks overlay first, then cooked base) */
		bool ReadHostSnapshot(TArray<uint8>& OutHostSnapshotBytes, bool* OutFromOverlay = nullptr) const;

		/**
		 * Commit updated/deleted modules (and optional HostSnapshot) to the single overlay ModuleCache.aspack.
		 * Uses O(1) append-only writes when dead space is bounded and automatically compacts via atomic rename
		 * when dead bytes exceed live bytes.
		 */
		bool CommitOverlayBatch(
			TConstArrayView<FModuleCacheArtifact> UpdatedArtifacts,
			TConstArrayView<FString> DeletedModules,
			TConstArrayView<uint8> OptionalHostSnapshot = TConstArrayView<uint8>()) const;

		/** Write a clean compacted single-file ModuleCache.aspack (used for Cook export and compaction) */
		static bool WriteCompactPackFile(
			const FString& PackFilePath,
			const FCompatFingerprint& Compat,
			TConstArrayView<FModuleCacheArtifact> Artifacts,
			TConstArrayView<uint8> OptionalHostSnapshot = TConstArrayView<uint8>());

		/** Read and validate the TOC of a standalone ModuleCache.aspack file */
		static bool ReadPackToc(
			const FString& PackFilePath,
			const FCompatFingerprint& ExpectedCompat,
			FModulePackToc& OutToc);

		/** Read and Blake3-verify a single module payload from a pack file using a previously loaded TOC */
		static bool ReadArtifactFromPack(
			const FString& PackFilePath,
			const FModulePackToc& Toc,
			const FString& ModuleName,
			FModuleCacheArtifact& OutArtifact);

		/** Read and Blake3-verify the embedded HostSnapshot from a pack file */
		static bool ReadHostSnapshotFromPack(
			const FString& PackFilePath,
			const FModulePackToc& Toc,
			TArray<uint8>& OutHostSnapshotBytes);

		/** Encode/Decode standalone payload bytes (public for unit testing) */
		static bool EncodePayloadBytes(const FModuleCacheArtifact& Artifact, TArray<uint8>& OutPayload, AS_NAMESPACE_QUALIFIER asSFingerprintDigest& OutBlake3);
		static bool DecodePayloadBytes(TConstArrayView<uint8> Payload, const FModuleCacheHeader& Header, FModuleCacheArtifact& OutArtifact);

		/** Asynchronously prune stale <CompatHash> subdirectories untouched for more than MaxAgeDays */
		static void PruneStaleCompatDirsAsync(const FString& OverlayRoot, const FString& KeepDirName, int32 MaxAgeDays = 14);

		/** Remove all files under the writable overlay root (invoked by as.Cache.Clear) */
		static void ClearOverlayRoot(const FString& OverlayRoot);

	private:
		FModuleCacheStoreConfig Config;

		mutable FCriticalSection TocCacheMutex;
		mutable bool bOverlayTocLoaded = false;
		mutable bool bOverlayTocValid = false;
		mutable FModulePackToc CachedOverlayToc;
		mutable bool bCookedTocLoaded = false;
		mutable bool bCookedTocValid = false;
		mutable FModulePackToc CachedCookedToc;

		void InvalidateCachedTocs() const;
		bool EnsureOverlayTocLocked() const;
		bool EnsureCookedTocLocked() const;

		static FCriticalSection& GetOverlayCommitLock();
		static bool AtomicWriteFile(const FString& TargetPath, TConstArrayView<uint8> Bytes);
		static void BuildPackHeaderBytes(const FCompatFingerprint& Compat, TArray<uint8>& OutBytes);
		static void BuildTocAndFooterBytes(const FModulePackToc& Toc, uint64 TocOffset, TArray<uint8>& OutBytes);
		static bool ReadRangeFromFile(const FString& FilePath, uint64 Offset, uint32 Size, TArray<uint8>& OutBytes);
	};
}
