#pragma once

#include "CoreMinimal.h"
#include "Core/Artifacts/AngelscriptArtifactIdentity.h"
#include "as_metadata_fingerprint.h"
#include "frontend/Basic/as_stable_key.h"

namespace UE::Angelscript::Tool
{
	struct FPackSourceFileHash
	{
		FString RelativePath;
		FAngelscriptHash256 ContentHash;
	};

	struct FPackModuleEntry
	{
		FString ModuleName;
		TArray<FPackSourceFileHash> SourceFileHashes;
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest ExportedInterfaceHash;
		TArray<FString> TopLevelSymbolNames;
		TArray<FString> ExplicitImportedModules;
		TArray<FString> ResolvedDependencyModules;
		uint64 PayloadOffset = 0;
		uint32 PayloadSize = 0;
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest PayloadBlake3;
	};

	struct FPackToc
	{
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest CompatDigest;
		uint64 HostSnapshotOffset = 0;
		uint32 HostSnapshotSize = 0;
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest HostSnapshotBlake3;
		TMap<FString, FPackModuleEntry> Modules;
	};

	class ANGELSCRIPTTOOLCORE_API FToolPackReader
	{
	public:
		/** Auto-discover the most recent valid ModuleCache.aspack given a project dir or script root */
		static FString AutoDiscoverPackPath(const FString& ProjectOrScriptRoot);

		/** Returns true if FilePath starts with the 'ASPK' single-file pack magic */
		static bool IsPackFile(const FString& FilePath);

		/** Read and Blake3-verify the TOC of a ModuleCache.aspack file */
		static bool ReadToc(const FString& PackPath, FPackToc& OutToc, FString& OutError);

		/** Read and Blake3-verify the embedded HostSnapshot bytes from a ModuleCache.aspack file */
		static bool ReadHostSnapshot(const FString& PackPath, const FPackToc& Toc, TArray<uint8>& OutHostBytes, FString& OutError);

		/** Read and Blake3-verify a module's DefinitionsBytes (skipping ModuleDescBytes and ByteCodeImageBytes) */
		static bool ReadModuleDefinitionsBytes(
			const FString& PackPath,
			const FPackToc& Toc,
			const FString& ModuleName,
			TArray<uint8>& OutDefsBytes,
			FString& OutError);
	};
}
