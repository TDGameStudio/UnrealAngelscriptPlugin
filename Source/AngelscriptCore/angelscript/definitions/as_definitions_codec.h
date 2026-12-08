/* Maintained Unreal AngelScript fork — versioned pointer-free definitions codec. */
#pragma once

#include "as_definitions.h"
#include "as_metadata_fingerprint.h"
#include "Containers/Array.h"
#include "Containers/Map.h"
#include "Containers/UnrealString.h"
#include "Templates/UniquePtr.h"

BEGIN_AS_NAMESPACE

enum class asEDefinitionsCodecStatus : uint8
{
	Succeeded = 0,
	InvalidArgument,
	UnfrozenDefinitions,
	UnsupportedEntity,
	BadMagic,
	UnknownVersion,
	Truncated,
	CorruptChecksum,
	Overflow,
	MissingDependencyType,
	DefinitionBuildFailed,
	TrailingData,
};

struct ANGELSCRIPTCORE_API asSDefinitionsExportSummary
{
	asSFingerprintDigest InterfaceHash;
	TArray<FString> TopLevelSymbolNames;
	TMap<asSStableKey, asSFingerprintDigest> SymbolContractDigests;
};

class asCStableIdentityRegistry;

class ANGELSCRIPTCORE_API asCDefinitionsCodec
{
public:
	static constexpr uint16 CurrentVersion = 2;

	/** Populate a compilation session's identity registry from a verified decoded asCDefinitions. */
	static void HydrateVerifiedIdentityRegistry(
		const asCDefinitions& Definitions,
		asCStableIdentityRegistry& Registry);

	/** Encode a frozen script asCDefinitions into versioned, pointer-free bytes with STRTAB/KEYTAB interning. */
	static asEDefinitionsCodecStatus Encode(
		const asCDefinitions& Definitions,
		TArray<uint8>& OutBytes,
		asSDefinitionsExportSummary* OutSummary = nullptr);

	/** Decode bytes back into a frozen asCDefinitions bound to the provided frozen Dependencies (Host + upstream scripts). */
	static asEDefinitionsCodecStatus Decode(
		TConstArrayView<uint8> Bytes,
		TConstArrayView<asCDefinitions*> Dependencies,
		TUniquePtr<asCDefinitions>& OutDefinitions,
		FString* OutErrorDetail = nullptr);

	/** Compute canonical ExportedInterfaceHash, TopLevelSymbolNames, and per-symbol contract digests. */
	static asEDefinitionsCodecStatus ComputeExportSummary(
		const asCDefinitions& Definitions,
		asSDefinitionsExportSummary& OutSummary);

	/** Compute a deterministic 256-bit digest of a frozen Host asCDefinitions for cache compatibility fingerprinting. */
	static asEDefinitionsCodecStatus ComputeHostDefinitionsDigest(
		const asCDefinitions& HostDefinitions,
		asSFingerprintDigest& OutDigest);
};

END_AS_NAMESPACE
