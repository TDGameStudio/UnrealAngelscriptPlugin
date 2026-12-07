#include "Core/AngelscriptModuleDependencyIndex.h"

#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_typeinfo.h"

void FAngelscriptModuleDependencyIndex::Reset()
{
	HeadersByModule.Reset();
	ForwardDeps.Reset();
	ForwardLayoutDeps.Reset();
	ExportedLayoutTypesByModule.Reset();
	ReverseDeps.Reset();
	LayoutReverseDeps.Reset();
}

void FAngelscriptModuleDependencyIndex::RemoveEdgesForConsumer(const FString& ConsumerModuleName)
{
	if (const TSet<FString>* OldForward = ForwardDeps.Find(ConsumerModuleName))
	{
		for (const FString& Provider : *OldForward)
		{
			if (TSet<FString>* Consumers = ReverseDeps.Find(Provider))
			{
				Consumers->Remove(ConsumerModuleName);
				if (Consumers->IsEmpty())
				{
					ReverseDeps.Remove(Provider);
				}
			}
		}
		ForwardDeps.Remove(ConsumerModuleName);
	}

	if (const TSet<FString>* OldLayout = ForwardLayoutDeps.Find(ConsumerModuleName))
	{
		for (const FString& Provider : *OldLayout)
		{
			if (TSet<FString>* Consumers = LayoutReverseDeps.Find(Provider))
			{
				Consumers->Remove(ConsumerModuleName);
				if (Consumers->IsEmpty())
				{
					LayoutReverseDeps.Remove(Provider);
				}
			}
		}
		ForwardLayoutDeps.Remove(ConsumerModuleName);
	}
}

void FAngelscriptModuleDependencyIndex::UpsertModule(
	const UE::Angelscript::ModuleCache::FModuleCacheHeader& Header,
	TSet<FString>&& LayoutDependencies,
	TSet<AS_NAMESPACE_QUALIFIER asSStableKey>&& ExportedLayoutTypeKeys)
{
	const FString& ModuleName = Header.ModuleName;
	if (ModuleName.IsEmpty())
	{
		return;
	}

	RemoveEdgesForConsumer(ModuleName);

	TSet<FString> NewForward;
	NewForward.Reserve(Header.ResolvedDependencies.Num() + Header.ExplicitImportedModules.Num());
	for (const UE::Angelscript::ModuleCache::FModuleDependencyRef& Dep : Header.ResolvedDependencies)
	{
		if (!Dep.ModuleName.IsEmpty() && Dep.ModuleName != ModuleName)
		{
			NewForward.Add(Dep.ModuleName);
		}
	}
	for (const FString& Imp : Header.ExplicitImportedModules)
	{
		if (!Imp.IsEmpty() && Imp != ModuleName)
		{
			NewForward.Add(Imp);
		}
	}
	for (const FString& LayoutDep : LayoutDependencies)
	{
		if (!LayoutDep.IsEmpty() && LayoutDep != ModuleName)
		{
			NewForward.Add(LayoutDep);
		}
	}

	for (const FString& Provider : NewForward)
	{
		ReverseDeps.FindOrAdd(Provider).Add(ModuleName);
	}

	LayoutDependencies.Remove(ModuleName);
	LayoutDependencies.Remove(FString());
	for (const FString& Provider : LayoutDependencies)
	{
		LayoutReverseDeps.FindOrAdd(Provider).Add(ModuleName);
	}

	HeadersByModule.Add(ModuleName, Header);
	if (!NewForward.IsEmpty())
	{
		ForwardDeps.Add(ModuleName, MoveTemp(NewForward));
	}
	if (!LayoutDependencies.IsEmpty())
	{
		ForwardLayoutDeps.Add(ModuleName, MoveTemp(LayoutDependencies));
	}
	if (!ExportedLayoutTypeKeys.IsEmpty())
	{
		ExportedLayoutTypesByModule.Add(ModuleName, MoveTemp(ExportedLayoutTypeKeys));
	}
	else
	{
		ExportedLayoutTypesByModule.Remove(ModuleName);
	}
}

void FAngelscriptModuleDependencyIndex::RemoveModule(const FString& ModuleName)
{
	RemoveEdgesForConsumer(ModuleName);
	HeadersByModule.Remove(ModuleName);
	ExportedLayoutTypesByModule.Remove(ModuleName);
}

void FAngelscriptModuleDependencyIndex::CollectTransitiveLayoutConsumers(
	const FString& ProviderModuleName,
	TSet<FString>& OutConsumers) const
{
	TArray<FString> Queue;
	Queue.Add(ProviderModuleName);
	int32 Head = 0;
	while (Head < Queue.Num())
	{
		const FString Current = Queue[Head++];
		if (const TSet<FString>* Direct = LayoutReverseDeps.Find(Current))
		{
			for (const FString& Consumer : *Direct)
			{
				if (Consumer != ProviderModuleName && !OutConsumers.Contains(Consumer))
				{
					OutConsumers.Add(Consumer);
					Queue.Add(Consumer);
				}
			}
		}
	}
}

bool FAngelscriptModuleDependencyIndex::HasLayoutContractChanged(
	const FString& ModuleName,
	const UE::Angelscript::ModuleCache::FModuleCacheHeader& NewHeader,
	const TSet<AS_NAMESPACE_QUALIFIER asSStableKey>& NewExportedLayoutTypeKeys) const
{
	const UE::Angelscript::ModuleCache::FModuleCacheHeader* OldHeader = HeadersByModule.Find(ModuleName);
	if (!OldHeader)
	{
		return !NewExportedLayoutTypeKeys.IsEmpty();
	}

	const TSet<AS_NAMESPACE_QUALIFIER asSStableKey>* OldLayoutKeys = ExportedLayoutTypesByModule.Find(ModuleName);
	const int32 OldCount = OldLayoutKeys ? OldLayoutKeys->Num() : 0;
	if (OldCount != NewExportedLayoutTypeKeys.Num())
	{
		return true;
	}
	if (OldCount == 0)
	{
		return false;
	}

	for (const AS_NAMESPACE_QUALIFIER asSStableKey& Key : *OldLayoutKeys)
	{
		if (!NewExportedLayoutTypeKeys.Contains(Key))
		{
			return true;
		}
		const AS_NAMESPACE_QUALIFIER asSFingerprintDigest* OldDigest = OldHeader->ExportedSymbolContracts.Find(Key);
		const AS_NAMESPACE_QUALIFIER asSFingerprintDigest* NewDigest = NewHeader.ExportedSymbolContracts.Find(Key);
		if (!OldDigest || !NewDigest || *OldDigest != *NewDigest)
		{
			return true;
		}
	}
	return false;
}

void FAngelscriptModuleDependencyIndex::ExtractLayoutMetadata(
	const asCDefinitions& Definitions,
	const TMap<const asCDefinitions*, FString>& DefsToModuleName,
	TSet<FString>& OutLayoutDependencies,
	TSet<AS_NAMESPACE_QUALIFIER asSStableKey>& OutExportedLayoutTypeKeys)
{
	OutLayoutDependencies.Reset();
	OutExportedLayoutTypeKeys.Reset();

	auto RecordProvider = [&](const asCTypeInfo* TypeInfo)
	{
		if (!TypeInfo)
		{
			return;
		}
		const asCDefinitions* OwnerDefs = TypeInfo->GetDefinitions();
		if (!OwnerDefs || OwnerDefs == &Definitions)
		{
			return;
		}
		if (const FString* ProviderName = DefsToModuleName.Find(OwnerDefs))
		{
			if (!ProviderName->IsEmpty())
			{
				OutLayoutDependencies.Add(*ProviderName);
			}
		}
	};

	for (asCTypeInfo* Type : Definitions.GetTypes())
	{
		const asCObjectType* Obj = CastToObjectType(Type);
		if (!Obj)
		{
			continue;
		}
		if (!Obj->GetStableKey().IsZero())
		{
			OutExportedLayoutTypeKeys.Add(Obj->GetStableKey());
		}

		// Base class and interfaces always create layout/vtable dependencies.
		RecordProvider(Obj->derivedFrom);
		for (asUINT i = 0; i < Obj->interfaces.GetLength(); ++i)
		{
			RecordProvider(Obj->interfaces[i]);
		}

		// Non-handle (by-value) member properties create a layout dependency on the field's type.
		for (asUINT i = 0; i < Obj->properties.GetLength(); ++i)
		{
			const asCObjectProperty* Prop = Obj->properties[i];
			if (!Prop)
			{
				continue;
			}
			if (!Prop->type.IsObjectHandle() && !Prop->type.IsReference())
			{
				RecordProvider(Prop->type.GetTypeInfo());
			}
		}
	}
}
