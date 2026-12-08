#pragma once

#include "CoreMinimal.h"

#include "RuntimeJIT/AngelscriptRuntimeJITBackend.h"

struct ANGELSCRIPTRUNTIME_API FAngelscriptRuntimeJITFactoryMetadataSnapshot
{
	FAngelscriptRuntimeJITBackendId BackendId;
	FString DisplayName;
	EAngelscriptRuntimeJITPlatform SupportedPlatforms =
		EAngelscriptRuntimeJITPlatform::None;
	EAngelscriptRuntimeJITBuildConfiguration SupportedConfigurations =
		EAngelscriptRuntimeJITBuildConfiguration::None;
	EAngelscriptRuntimeJITCapability SupportedCapabilities =
		EAngelscriptRuntimeJITCapability::ScalarWholeFunction;
	EAngelscriptRuntimeJITCompileConcurrency CompileConcurrency =
		EAngelscriptRuntimeJITCompileConcurrency::SerializedPerSession;
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptRuntimeJITDiscoveredBackend
{
	UClass* BackendClass = nullptr;
	const UAngelscriptRuntimeJITBackend* CDO = nullptr;
	FAngelscriptRuntimeJITFactoryMetadataSnapshot Metadata;
	bool bMetadataValid = false;
	bool bAvailable = false;
	FString Summary;
};

enum class EAngelscriptRuntimeJITFactorySelectionCode : uint8
{
	Selected = 0,
	MissingBackend,
	DuplicateBackendId,
	InvalidFactoryMetadata,
	UnsupportedPlatform,
	UnsupportedConfiguration,
};

struct ANGELSCRIPTRUNTIME_API FAngelscriptRuntimeJITFactorySelection
{
	EAngelscriptRuntimeJITFactorySelectionCode Code =
		EAngelscriptRuntimeJITFactorySelectionCode::MissingBackend;
	EAngelscriptRuntimeJITContractValidationCode ValidationCode =
		EAngelscriptRuntimeJITContractValidationCode::Valid;
	IAngelscriptRuntimeJITBackendFactory* InjectedFactory = nullptr;
	const UAngelscriptRuntimeJITBackend* ReflectedBackend = nullptr;
	FAngelscriptRuntimeJITFactoryMetadataSnapshot Metadata;

	bool IsSelected() const
	{
		return Code == EAngelscriptRuntimeJITFactorySelectionCode::Selected
			&& (InjectedFactory != nullptr || ReflectedBackend != nullptr);
	}
};

class ANGELSCRIPTRUNTIME_API FAngelscriptRuntimeJITBackendRegistry
{
public:
	/** Discover all concrete UAngelscriptRuntimeJITBackend subclasses via UObject reflection (GameThread only) */
	static TArray<FAngelscriptRuntimeJITDiscoveredBackend> DiscoverAll();

	/** Resolve a BackendId or UClass name string (case-insensitive) to a canonical BackendId */
	static bool TryResolveBackendId(
		FStringView Text,
		FAngelscriptRuntimeJITBackendId& OutBackendId,
		TConstArrayView<IAngelscriptRuntimeJITBackendFactory*> InjectedFactories = {});

	/** Format a concise comma-separated list of all discovered backend IDs for diagnostics */
	static FString FormatDiscoveredBackendList(
		TConstArrayView<IAngelscriptRuntimeJITBackendFactory*> InjectedFactories = {});

	static FAngelscriptRuntimeJITFactorySelection Select(
		const FAngelscriptRuntimeJITBackendId& BackendId,
		EAngelscriptRuntimeJITPlatform Platform,
		EAngelscriptRuntimeJITBuildConfiguration Configuration,
		TConstArrayView<IAngelscriptRuntimeJITBackendFactory*> InjectedFactories = {});
};

class FAngelscriptRuntimeJITBackendSessionOwner;

struct ANGELSCRIPTRUNTIME_API FAngelscriptRuntimeJITSessionCreateResult
{
	EAngelscriptRuntimeJITFactorySelectionCode Code =
		EAngelscriptRuntimeJITFactorySelectionCode::MissingBackend;
	EAngelscriptRuntimeJITContractValidationCode ValidationCode =
		EAngelscriptRuntimeJITContractValidationCode::Valid;
	TUniquePtr<FAngelscriptRuntimeJITBackendSessionOwner> Owner;

	bool IsCreated() const
	{
		return Code == EAngelscriptRuntimeJITFactorySelectionCode::Selected
			&& Owner.IsValid();
	}
};

class ANGELSCRIPTRUNTIME_API FAngelscriptRuntimeJITBackendSessionOwner final
{
public:
	static FAngelscriptRuntimeJITSessionCreateResult Create(
		const FAngelscriptRuntimeJITBackendSessionConfig& Config,
		TConstArrayView<IAngelscriptRuntimeJITBackendFactory*> InjectedFactories = {});

	~FAngelscriptRuntimeJITBackendSessionOwner();

	FAngelscriptRuntimeJITCompileResult Compile(
		const FAngelscriptRuntimeJITCompileSnapshotView& Snapshot);
	void Cancel(uint64 CancellationGeneration);

	bool RequiresSerializedCompilation() const
	{
		return Metadata.CompileConcurrency
			== EAngelscriptRuntimeJITCompileConcurrency::SerializedPerSession;
	}

	const FAngelscriptRuntimeJITFactoryMetadataSnapshot& GetMetadata() const
	{
		return Metadata;
	}

	uint64 GetEngineNamespace() const
	{
		return EngineNamespace;
	}

private:
	FAngelscriptRuntimeJITBackendSessionOwner(
		FAngelscriptRuntimeJITFactoryMetadataSnapshot InMetadata,
		uint64 InEngineNamespace,
		EAngelscriptRuntimeJITPlatform InPlatform,
		EAngelscriptRuntimeJITBuildConfiguration InConfiguration,
		TUniquePtr<IAngelscriptRuntimeJITBackendSession> InSession);

	FAngelscriptRuntimeJITFactoryMetadataSnapshot Metadata;
	uint64 EngineNamespace = 0;
	EAngelscriptRuntimeJITPlatform Platform =
		EAngelscriptRuntimeJITPlatform::None;
	EAngelscriptRuntimeJITBuildConfiguration Configuration =
		EAngelscriptRuntimeJITBuildConfiguration::None;
	TUniquePtr<IAngelscriptRuntimeJITBackendSession> Session;
	FCriticalSection CompileMutex;
};
