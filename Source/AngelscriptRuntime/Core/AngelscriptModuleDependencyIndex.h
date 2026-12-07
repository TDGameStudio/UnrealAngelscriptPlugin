#pragma once

#include "CoreMinimal.h"
#include "ModuleCache/AngelscriptModuleCacheTypes.h"

class asCDefinitions;

/**
 * In-memory module dependency index retained for every compiled or cache-loaded
 * AngelScript module regardless of whether disk ModuleCache is enabled.
 *
 * Maintains per-module FModuleCacheHeader contracts plus O(1) reverse adjacency
 * sets distinguishing general symbol references from layout/inheritance edges
 * (base classes and by-value struct/object member fields).
 */
class ANGELSCRIPTRUNTIME_API FAngelscriptModuleDependencyIndex
{
public:
	void Reset();

	bool IsEmpty() const { return HeadersByModule.IsEmpty(); }
	int32 Num() const { return HeadersByModule.Num(); }

	const UE::Angelscript::ModuleCache::FModuleCacheHeader* FindHeader(const FString& ModuleName) const
	{
		return HeadersByModule.Find(ModuleName);
	}

	const TMap<FString, UE::Angelscript::ModuleCache::FModuleCacheHeader>& GetAllHeaders() const
	{
		return HeadersByModule;
	}

	void UpsertModule(
		const UE::Angelscript::ModuleCache::FModuleCacheHeader& Header,
		TSet<FString>&& LayoutDependencies,
		TSet<AS_NAMESPACE_QUALIFIER asSStableKey>&& ExportedLayoutTypeKeys);

	void RemoveModule(const FString& ModuleName);

	const TSet<FString>* FindDirectConsumers(const FString& ProviderModuleName) const
	{
		return ReverseDeps.Find(ProviderModuleName);
	}

	const TSet<FString>* FindDirectLayoutConsumers(const FString& ProviderModuleName) const
	{
		return LayoutReverseDeps.Find(ProviderModuleName);
	}

	void CollectTransitiveLayoutConsumers(
		const FString& ProviderModuleName,
		TSet<FString>& OutConsumers) const;

	/**
	 * Returns true if any layout-bearing type (class/struct) exported by ModuleName
	 * changed its contract digest, was removed, or was newly added in NewHeader.
	 */
	bool HasLayoutContractChanged(
		const FString& ModuleName,
		const UE::Angelscript::ModuleCache::FModuleCacheHeader& NewHeader,
		const TSet<AS_NAMESPACE_QUALIFIER asSStableKey>& NewExportedLayoutTypeKeys) const;

	/**
	 * Extract layout/inheritance dependency module names (base classes, interfaces,
	 * and by-value member fields) and exported layout-bearing type keys from a frozen asCDefinitions.
	 */
	static void ExtractLayoutMetadata(
		const asCDefinitions& Definitions,
		const TMap<const asCDefinitions*, FString>& DefsToModuleName,
		TSet<FString>& OutLayoutDependencies,
		TSet<AS_NAMESPACE_QUALIFIER asSStableKey>& OutExportedLayoutTypeKeys);

private:
	void RemoveEdgesForConsumer(const FString& ConsumerModuleName);

	TMap<FString, UE::Angelscript::ModuleCache::FModuleCacheHeader> HeadersByModule;
	TMap<FString, TSet<FString>> ForwardDeps;
	TMap<FString, TSet<FString>> ForwardLayoutDeps;
	TMap<FString, TSet<AS_NAMESPACE_QUALIFIER asSStableKey>> ExportedLayoutTypesByModule;

	TMap<FString, TSet<FString>> ReverseDeps;
	TMap<FString, TSet<FString>> LayoutReverseDeps;
};
