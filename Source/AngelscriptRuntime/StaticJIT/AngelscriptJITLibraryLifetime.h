#pragma once

#include "CoreMinimal.h"

#include "StaticJIT/AngelscriptJITLibrary.h"

#include "Templates/SharedPointer.h"

enum class EAngelscriptJITLibraryCodeLifetime : uint8
{
	LogicalOnly = 0,
	PinnedDynamicModule,
	ProcessLifetimeImage,
};

/**
 * Runtime-owned immutable lease for one Provider generation.
 *
 * A Registry catalog retains this object together with copied provider data.
 * For a loaded dynamic provider the lease resolves every published entry-point
 * address and owns an additional platform reference for each containing code
 * image. ModuleManager and Live Coding may therefore drop their references
 * without unmapping entry points still reachable through retired Bindings. The
 * lease and its deleter live in AngelscriptRuntime, never in generated code.
 */
class ANGELSCRIPTRUNTIME_API FAngelscriptJITLibraryLifetime final
{
public:
	static TSharedRef<const FAngelscriptJITLibraryLifetime,
		ESPMode::ThreadSafe> CreateLogical(
		const FAngelscriptJITLibraryId& ProviderId,
		const FAngelscriptJITLibraryGeneration& ProviderGeneration,
		FStringView OwnerModuleName);

	static TSharedRef<const FAngelscriptJITLibraryLifetime,
		ESPMode::ThreadSafe> AcquireForLoadedProvider(
		const FAngelscriptJITLibraryView& View);

	~FAngelscriptJITLibraryLifetime();

	const FAngelscriptJITLibraryId& GetProviderId() const
	{
		return ProviderId;
	}

	const FAngelscriptJITLibraryGeneration& GetProviderGeneration() const
	{
		return ProviderGeneration;
	}

	const FString& GetOwnerModuleName() const
	{
		return OwnerModuleName;
	}

	TConstArrayView<FString> GetPinnedModuleFilenames() const
	{
		return PinnedModuleFilenames;
	}

	EAngelscriptJITLibraryCodeLifetime GetCodeLifetime() const
	{
		return CodeLifetime;
	}

	bool KeepsCodeMapped() const
	{
		return bKeepsCodeMapped;
	}

private:
	FAngelscriptJITLibraryLifetime(
		const FAngelscriptJITLibraryId& InProviderId,
		const FAngelscriptJITLibraryGeneration& InProviderGeneration,
		FStringView InOwnerModuleName);

	FAngelscriptJITLibraryId ProviderId;
	FAngelscriptJITLibraryGeneration ProviderGeneration;
	FString OwnerModuleName;
	TArray<FString> PinnedModuleFilenames;
	EAngelscriptJITLibraryCodeLifetime CodeLifetime =
		EAngelscriptJITLibraryCodeLifetime::LogicalOnly;
	TArray<void*> PinnedModuleHandles;
	bool bKeepsCodeMapped = false;
};
