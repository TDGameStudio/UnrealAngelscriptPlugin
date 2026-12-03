#pragma once

#include "CoreMinimal.h"
#include "ModuleCache/AngelscriptModuleCacheTypes.h"

class asCDefinitions;

namespace UE::Angelscript::ModuleCache
{
	struct ANGELSCRIPTRUNTIME_API FCompatFingerprintInput
	{
		const asCDefinitions* HostDefinitions = nullptr;
		bool bAutomaticImports = true;
		bool bOptimizeByteCode = false;
		bool bFloatIsFloat64 = true;
		bool bExpandDefaultArrayToTemplate = true;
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

	class ANGELSCRIPTRUNTIME_API FModuleCacheStore
	{
	public:
		/** Returns whether module caching is globally enabled (checks -NoAngelscriptCache and as.Cache.Enabled CVar). */
		static bool IsCacheEnabledByGlobalConfig();

		/** Compute Clang-style Strict Context Hash covering ABI, codecs, options, macros, and Host bindings. */
		static FCompatFingerprint ComputeCompatFingerprint(const FCompatFingerprintInput& Input);

		/** Default writable overlay root: <ProjectSavedDir>/AngelscriptCache */
		static FString GetDefaultWritableOverlayRoot();

		/** Default read-only cooked base root: <ProjectContentDir>/ScriptCache */
		static FString GetDefaultCookedBaseRoot();

		/** Deterministic filename for a module: <Blake3(ModuleName)[0..15]>.asmod */
		static FString MakeModuleFilename(const FString& ModuleName);

		explicit FModuleCacheStore(const FModuleCacheStoreConfig& InConfig);

		const FCompatFingerprint& GetCompat() const { return Config.Compat; }
		FString GetOverlayCompatDir() const;
		FString GetCookedBaseCompatDir() const;

		/** Load rebuildable ModuleIndex.bin (overlay first, merged with cooked base); falls back to scanning .asmod headers. */
		FModuleCacheIndex LoadMergedIndex() const;

		/** Read only the header of a single module (checks overlay first, then cooked base). */
		bool ReadHeader(const FString& ModuleName, FModuleCacheHeader& OutHeader, bool* OutFromOverlay = nullptr) const;

		/** Read and verify a full .asmod artifact (checks overlay first, then cooked base). */
		bool ReadArtifact(const FString& ModuleName, FModuleCacheArtifact& OutArtifact, bool* OutFromOverlay = nullptr) const;

		/** Atomically write a .asmod artifact to the writable overlay (lock-free tmp + rename). Returns false safely if read-only or busy. */
		bool WriteArtifact(const FModuleCacheArtifact& Artifact) const;

		/** Delete a stale module cache file from the writable overlay (e.g. when a .as file is deleted). */
		void DeleteOverlayModule(const FString& ModuleName) const;

		/** Atomically write ModuleIndex.bin to the writable overlay (or to an explicit target directory for Cook). */
		bool SaveIndex(const FModuleCacheIndex& Index, const FString& ExplicitDir = FString()) const;

		/** Write an artifact directly into an explicit target directory (used by Cook export). */
		static bool WriteArtifactToDirectory(const FString& TargetDir, const FModuleCacheArtifact& Artifact);

		/** Encode/Decode .asmod wire format (public for unit testing). */
		static bool EncodeArtifactBytes(const FModuleCacheArtifact& Artifact, TArray<uint8>& OutBytes);
		static bool DecodeHeaderOnly(TConstArrayView<uint8> Bytes, FModuleCacheHeader& OutHeader);
		static bool DecodeArtifactBytes(TConstArrayView<uint8> Bytes, FModuleCacheArtifact& OutArtifact);

		/** Asynchronously prune stale <CompatHash> subdirectories untouched for more than MaxAgeDays. */
		static void PruneStaleCompatDirsAsync(const FString& OverlayRoot, const FString& KeepDirName, int32 MaxAgeDays = 14);

		/** Remove all files under the writable overlay root (invoked by as.Cache.Clear). */
		static void ClearOverlayRoot(const FString& OverlayRoot);

	private:
		FModuleCacheStoreConfig Config;

		static bool AtomicWriteFile(const FString& TargetPath, TConstArrayView<uint8> Bytes);
		static bool LoadIndexFromDir(const FString& Dir, const FCompatFingerprint& ExpectedCompat, FModuleCacheIndex& OutIndex);
		static void ScanHeadersInDir(const FString& Dir, const FCompatFingerprint& ExpectedCompat, TMap<FString, FModuleCacheHeader>& OutModules);
	};
}
