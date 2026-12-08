#pragma once

#include "CoreMinimal.h"
#include "Core/Artifacts/AngelscriptArtifactIdentity.h"
#include "as_metadata_fingerprint.h"
#include "frontend/Basic/as_stable_key.h"

namespace UE::Angelscript::ModuleCache
{
	static constexpr uint32 CurrentFormatVersion = 3;
	static constexpr uint32 CurrentIndexVersion = 2;

	enum class ECompressionKind : uint8
	{
		None = 0,
		LZ4 = 1,
	};

	struct ANGELSCRIPTRUNTIME_API FCompatFingerprint
	{
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest Digest;

		bool IsValid() const { return !Digest.IsZero(); }
		FString ToHexString() const { return Digest.ToHexString(); }
		FString ToShortDirName() const
		{
			const FString Hex = Digest.ToHexString();
			return Hex.Len() >= 12 ? Hex.Left(12) : Hex;
		}
		bool operator==(const FCompatFingerprint& Other) const { return Digest == Other.Digest; }
		bool operator!=(const FCompatFingerprint& Other) const { return Digest != Other.Digest; }
	};

	struct FSourceFileHashEntry
	{
		FString RelativePath;
		FAngelscriptHash256 ContentHash;
		int64 FileSizeBytes = -1;
		int64 MTimeTicks = 0;
	};

	struct FModuleDependencyRef
	{
		FString ModuleName;
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest ExportedInterfaceHash;
	};

	struct FSymbolRequirementRef
	{
		FString ProviderModuleName;
		AS_NAMESPACE_QUALIFIER asSStableKey SymbolKey;
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest ContractDigest;
	};

	struct ANGELSCRIPTRUNTIME_API FModuleCacheHeader
	{
		uint32 FormatVersion = CurrentFormatVersion;
		ECompressionKind Compression = ECompressionKind::None;
		FCompatFingerprint Compat;
		FString ModuleName;
		TArray<FSourceFileHashEntry> SourceFileHashes;
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest ExportedInterfaceHash;
		TArray<FString> TopLevelSymbolNames;
		TArray<FString> ReferencedSymbolNames;
		TMap<AS_NAMESPACE_QUALIFIER asSStableKey, AS_NAMESPACE_QUALIFIER asSFingerprintDigest> ExportedSymbolContracts;
		TArray<FString> ExplicitImportedModules;
		TArray<FModuleDependencyRef> ResolvedDependencies;
		TArray<FSymbolRequirementRef> SymbolRequirements;
		uint32 PayloadSize = 0;
		AS_NAMESPACE_QUALIFIER asSFingerprintDigest PayloadBlake3;
	};

	struct ANGELSCRIPTRUNTIME_API FModuleCacheArtifact
	{
		FModuleCacheHeader Header;
		TArray<uint8> ModuleDescBytes;
		TArray<uint8> DefinitionsBytes;
		TArray<uint8> ByteCodeImageBytes;
	};

	struct ANGELSCRIPTRUNTIME_API FModuleCacheStats
	{
		int32 TotalModules = 0;
		int32 HitFromOverlay = 0;
		int32 HitFromCookedBase = 0;
		int32 EarlyCutoffHits = 0;
		int32 CompiledModules = 0;
		int32 FallbackModules = 0;
		int32 WrittenModules = 0;
		int32 StatFastPathFiles = 0;
		int32 HashedFallbackFiles = 0;
		bool bStrictHashMode = false;
		double SourceHashMs = 0.0;
		double DecodeVerifyMs = 0.0;
		double CompileMs = 0.0;
		double LinkRegisterMs = 0.0;

		int32 TotalHits() const { return HitFromOverlay + HitFromCookedBase; }
	};
}
