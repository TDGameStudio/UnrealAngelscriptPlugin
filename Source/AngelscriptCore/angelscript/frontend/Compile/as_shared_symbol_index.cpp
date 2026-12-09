/* Maintained Unreal AngelScript fork — thread-safe read-only shared symbol index implementation. */
#include "frontend/Compile/as_shared_symbol_index.h"

#include "as_definitions_codec.h"
#include "as_namespace.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptfunction.h"
#include "as_typeinfo.h"
#include <mutex>

BEGIN_AS_NAMESPACE

namespace
{
	bool PopulateLayerFromClosure(
		asCSharedSymbolIndexLayer& TargetLayer,
		const asCSharedSymbolIndexLayer* ConflictLayer,
		const TArray<asCDefinitions*>& Closure,
		asCStableIdentityRegistry& Registry,
		bool bAllowTransportOnlyHostSkip)
	{
		// Hydrate verified codec-restored definitions into the indexing registry once.
		for (asCDefinitions* Item : Closure)
		{
			if (Item && Item->IsRestoredFromVerifiedCodec())
			{
				asCDefinitionsCodec::HydrateVerifiedIdentityRegistry(*Item, Registry);
			}
		}

		// Stage into temporary deltas so a conflict or validation failure leaves TargetLayer untouched.
		TMap<FString, asSSharedTypeEntry> StagedTypes;
		TMap<asSStableKey, asSSharedTypeEntry> StagedTypesByKey;
		TMap<FString, asSSharedEnumEntry> StagedEnums;
		TMap<FString, TArray<asSSharedCallableEntry>> StagedCallables;
		TSet<asSStableKey> StagedCallableOwners;
		TMap<asSStableKey, asSSharedObjectEntry> StagedObjects;
		TMap<asSStableKey, TMap<FString, asSSharedPropertyEntry>> StagedProperties;
		TMap<FString, TArray<asSSharedGlobalEntry>> StagedGlobals;

		int32 TotalTypes = 0, TotalFuncs = 0, TotalGlobals = 0;
		for (asCDefinitions* Item : Closure)
		{
			if (!Item) continue;
			TotalTypes += Item->GetTypes().Num();
			TotalFuncs += Item->GetFunctions().Num();
			TotalGlobals += Item->GetGlobals().Num();
		}
		StagedTypes.Reserve(TotalTypes);
		StagedTypesByKey.Reserve(TotalTypes);
		StagedObjects.Reserve(TotalTypes);
		StagedCallables.Reserve(TotalFuncs / 2 + 8);
		StagedGlobals.Reserve(TotalGlobals);

		for (asCDefinitions* Item : Closure)
		{
			if (!Item) continue;
			const bool bIsHost = Item->GetOptions().Kind == asETypeInfoKind::HostProcess;

			for (asCTypeInfo* Type : Item->GetTypes())
			{
				if (!Type) continue;
				const asSStableKey TypeKey = Type->GetStableKey();
				if (!TypeKey.IsZero())
				{
					StagedTypesByKey.Add(TypeKey, asSSharedTypeEntry{ TypeKey, Type, Item });
					if (asCObjectType* Object = CastToObjectType(Type))
					{
						StagedObjects.Add(TypeKey, asSSharedObjectEntry{ Object, Item });
					}
				}
				asSNominalTypeDescriptor Decl;
				if (Registry.ResolveNominalType(TypeKey, Decl) != asETypeIdentityStatus::Succeeded)
				{
					if (asCObjectType* Object = CastToObjectType(Type); Object && !TypeKey.IsZero() && Object->localProperties.GetLength() > 0)
					{
						const asUINT PropLen = Object->localProperties.GetLength();
						TMap<FString, asSSharedPropertyEntry>& PropMap = StagedProperties.FindOrAdd(TypeKey);
						PropMap.Reserve(PropLen);
						for (asUINT Index = 0; Index < PropLen; ++Index)
						{
							const asCObjectProperty* Property = Object->localProperties[Index];
							if (!Property) continue;
							asSSharedPropertyEntry Entry;
							Entry.StableScope = TEXT("host");
							Entry.OwnerKey = TypeKey;
							Entry.PropName = UTF8_TO_TCHAR(Property->name.AddressOf());
							Entry.Property = Property;
							Entry.Set = Item;
							PropMap.Add(Entry.PropName, MoveTemp(Entry));
						}
					}
					continue;
				}
				TArray<FString> Parts = Decl.NamespacePath;
				TArray<FString> Owners;
				asSStableKey Owner = Decl.Owner;
				for (int32 Depth = 0; !Owner.IsZero(); ++Depth)
				{
					asSNominalTypeDescriptor Parent;
					if (Depth >= 64 || Registry.ResolveNominalType(Owner, Parent) != asETypeIdentityStatus::Succeeded)
					{
						return false;
					}
					Owners.Insert(Parent.Name, 0);
					Owner = Parent.Owner;
				}
				Parts.Append(Owners);
				Parts.Add(Decl.Name);
				const FString Name = FString::Join(Parts, TEXT("::"));

				if (StagedTypes.Contains(Name)
					|| TargetLayer.Types.Contains(Name)
					|| (ConflictLayer && ConflictLayer->Types.Contains(Name)))
				{
					return false;
				}

				asSSharedTypeEntry TypeEntry;
				TypeEntry.DeclKey = Type->GetStableKey();
				TypeEntry.TypeInfo = Type;
				TypeEntry.Set = Item;
				StagedTypes.Add(Name, TypeEntry);
				StagedTypesByKey.Add(TypeEntry.DeclKey, TypeEntry);

				if (Type->GetFlags() & asOBJ_ENUM)
				{
					const auto* Enum = static_cast<const asCEnumType*>(Type);
					for (asUINT Index = 0; Index < Enum->GetEnumValueCount(); ++Index)
					{
						const char* ValueName = Enum->GetEnumValueByIndex(Index, nullptr);
						if (!ValueName) return false;
						asSSharedEnumEntry Entry;
						Entry.StableScope = Decl.StableScope;
						Entry.OwnerKey = Enum->GetStableKey();
						Entry.ValueName = UTF8_TO_TCHAR(ValueName);
						Entry.Enum = Enum;
						Entry.Set = Item;
						Entry.EnumIndex = Index;
						StagedEnums.Add(Name + TEXT("::") + Entry.ValueName, MoveTemp(Entry));
					}
				}

				if (asCObjectType* Object = CastToObjectType(Type))
				{
					StagedObjects.Add(Object->GetStableKey(), asSSharedObjectEntry{ Object, Item });
					const asUINT PropLen = Object->localProperties.GetLength();
					if (PropLen > 0)
					{
						TMap<FString, asSSharedPropertyEntry>& PropMap = StagedProperties.FindOrAdd(Object->GetStableKey());
						PropMap.Reserve(PropLen);
						for (asUINT Index = 0; Index < PropLen; ++Index)
						{
							const asCObjectProperty* Property = Object->localProperties[Index];
							if (!Property) continue;
							asSSharedPropertyEntry Entry;
							Entry.StableScope = Decl.StableScope;
							Entry.OwnerKey = Object->GetStableKey();
							Entry.PropName = UTF8_TO_TCHAR(Property->name.AddressOf());
							Entry.Property = Property;
							Entry.Set = Item;
							PropMap.Add(Entry.PropName, MoveTemp(Entry));
						}
					}
				}
			}

			for (asCScriptFunction* Function : Item->GetFunctions())
			{
				if (!Function || Function->IsMetadataCallableSignature() || Function->name.GetLength() == 0) continue;
				asSFunctionIdentityDescriptor Descriptor;
				if (Registry.ResolveFunction(Function->GetStableKey(), Descriptor) != asETypeIdentityStatus::Succeeded)
				{
					bool bResolvedFromItem = false;
					if (Item->GetIdentityContext()
						&& Item->GetIdentityContext()->GetIdentityRegistry().ResolveFunction(Function->GetStableKey(), Descriptor) == asETypeIdentityStatus::Succeeded)
					{
						if (!bAllowTransportOnlyHostSkip)
						{
							Registry.RegisterVerifiedFunctionKey(Function->GetStableKey(), Descriptor);
						}
						bResolvedFromItem = true;
					}
					if (!bResolvedFromItem)
					{
						if (bIsHost || bAllowTransportOnlyHostSkip) continue;
						return false;
					}
				}
				asSSharedCallableEntry Entry;
				Entry.Key = Function->GetStableKey();
				Entry.OwnerKey = Descriptor.Owner;
				Entry.Function = Function;
				Entry.Set = Item;
				Entry.bConstMethod = Function->IsReadOnly();

				const FString Name = UTF8_TO_TCHAR(Function->name.AddressOf());
				FString Qualified = Name;
				if (Function->nameSpace && Function->nameSpace->name.GetLength() > 0)
				{
					Qualified = FString(UTF8_TO_TCHAR(Function->nameSpace->name.AddressOf())) + TEXT("::") + Name;
				}
				if (Function->objectType)
				{
					Qualified = FString(UTF8_TO_TCHAR(Function->objectType->name.AddressOf())) + TEXT("::") + Name;
				}
				Entry.QualifiedName = Qualified;
				if (!Entry.OwnerKey.IsZero())
				{
					StagedCallableOwners.Add(Entry.OwnerKey);
				}
				StagedCallables.FindOrAdd(Qualified).Add(MoveTemp(Entry));
			}

			for (const asCGlobalProperty* Global : Item->GetGlobals())
			{
				asSDeclarationIdentityDescriptor Identity;
				if (!Global || Registry.ResolveDeclaration(Global->GetStableKey(), Identity) != asETypeIdentityStatus::Succeeded
					|| Identity.Kind != asEDeclarationIdentityKind::GlobalVariable)
				{
					continue;
				}
				FString Name = UTF8_TO_TCHAR(Global->name.AddressOf());
				if (Global->nameSpace && Global->nameSpace->name.GetLength() > 0)
				{
					Name = FString(UTF8_TO_TCHAR(Global->nameSpace->name.AddressOf())) + TEXT("::") + Name;
				}
				TArray<asSSharedGlobalEntry>& GlobalEntries = StagedGlobals.FindOrAdd(Name);
				bool bDuplicate = false;
				for (const asSSharedGlobalEntry& Existing : GlobalEntries)
				{
					if (Existing.Global == Global) { bDuplicate = true; break; }
				}
				if (!bDuplicate)
				{
					GlobalEntries.Add(asSSharedGlobalEntry{ Global, Item });
				}
			}
		}

		// Commit staged deltas into TargetLayer.
		for (asCDefinitions* Item : Closure)
		{
			if (!Item || TargetLayer.SetLookup.Contains(Item)) continue;
			TargetLayer.SetLookup.Add(Item);
			TargetLayer.Sets.Add(Item);
			if (Item->IsRestoredFromVerifiedCodec())
			{
				TargetLayer.CodecRestoredSets.Add(Item);
			}
		}
		TargetLayer.Types.Append(MoveTemp(StagedTypes));
		TargetLayer.TypesByKey.Append(MoveTemp(StagedTypesByKey));
		TargetLayer.EnumConstants.Append(MoveTemp(StagedEnums));
		TargetLayer.Objects.Append(MoveTemp(StagedObjects));
		for (auto& Pair : StagedProperties)
		{
			TargetLayer.Properties.FindOrAdd(Pair.Key).Append(MoveTemp(Pair.Value));
		}
		for (auto& Pair : StagedCallables)
		{
			TargetLayer.Callables.FindOrAdd(Pair.Key).Append(MoveTemp(Pair.Value));
		}
		TargetLayer.CallableOwners.Append(MoveTemp(StagedCallableOwners));
		for (auto& Pair : StagedGlobals)
		{
			TArray<asSSharedGlobalEntry>& Dest = TargetLayer.Globals.FindOrAdd(Pair.Key);
			for (const asSSharedGlobalEntry& Entry : Pair.Value)
			{
				bool bAlreadyPresent = false;
				for (const asSSharedGlobalEntry& Existing : Dest)
				{
					if (Existing.Global == Entry.Global) { bAlreadyPresent = true; break; }
				}
				if (!bAlreadyPresent)
				{
					Dest.Add(Entry);
				}
			}
		}

		return true;
	}
}

asCSharedSymbolIndexSnapshot::asCSharedSymbolIndexSnapshot(
	TSharedPtr<const asCTypeContext, ESPMode::ThreadSafe> InTypeContext,
	TSharedPtr<const asCSharedSymbolIndexLayer, ESPMode::ThreadSafe> InHostLayer,
	TSharedPtr<const asCSharedSymbolIndexLayer, ESPMode::ThreadSafe> InScriptLayer)
	: TypeContext(MoveTemp(InTypeContext))
	, HostLayer(MoveTemp(InHostLayer))
	, ScriptLayer(MoveTemp(InScriptLayer))
{
}

bool asCSharedSymbolIndexSnapshot::ContainsDefinitions(const asCDefinitions* Set) const
{
	if (!Set) return false;
	asCDefinitions* MutableSet = const_cast<asCDefinitions*>(Set);
	if (ScriptLayer.IsValid() && ScriptLayer->SetLookup.Contains(MutableSet)) return true;
	if (HostLayer.IsValid() && HostLayer->SetLookup.Contains(MutableSet)) return true;
	return false;
}

const asSSharedTypeEntry* asCSharedSymbolIndexSnapshot::FindType(const FString& Name) const
{
	if (ScriptLayer.IsValid())
	{
		if (const asSSharedTypeEntry* Found = ScriptLayer->Types.Find(Name)) return Found;
	}
	if (HostLayer.IsValid())
	{
		if (const asSSharedTypeEntry* Found = HostLayer->Types.Find(Name)) return Found;
	}
	return nullptr;
}

const asSSharedTypeEntry* asCSharedSymbolIndexSnapshot::FindTypeByKey(const asSStableKey& DeclKey) const
{
	if (ScriptLayer.IsValid())
	{
		if (const asSSharedTypeEntry* Found = ScriptLayer->TypesByKey.Find(DeclKey)) return Found;
	}
	if (HostLayer.IsValid())
	{
		if (const asSSharedTypeEntry* Found = HostLayer->TypesByKey.Find(DeclKey)) return Found;
	}
	return nullptr;
}

const asSSharedObjectEntry* asCSharedSymbolIndexSnapshot::FindObject(const asSStableKey& Key) const
{
	if (ScriptLayer.IsValid())
	{
		if (const asSSharedObjectEntry* Found = ScriptLayer->Objects.Find(Key)) return Found;
	}
	if (HostLayer.IsValid())
	{
		if (const asSSharedObjectEntry* Found = HostLayer->Objects.Find(Key)) return Found;
	}
	return nullptr;
}

const asSSharedEnumEntry* asCSharedSymbolIndexSnapshot::FindEnumConstant(const FString& QualifiedName) const
{
	if (ScriptLayer.IsValid())
	{
		if (const asSSharedEnumEntry* Found = ScriptLayer->EnumConstants.Find(QualifiedName)) return Found;
	}
	if (HostLayer.IsValid())
	{
		if (const asSSharedEnumEntry* Found = HostLayer->EnumConstants.Find(QualifiedName)) return Found;
	}
	return nullptr;
}

const asSSharedPropertyEntry* asCSharedSymbolIndexSnapshot::FindProperty(const asSStableKey& OwnerKey, const FString& PropName) const
{
	if (ScriptLayer.IsValid())
	{
		if (const auto* PropMap = ScriptLayer->Properties.Find(OwnerKey))
		{
			if (const asSSharedPropertyEntry* Found = PropMap->Find(PropName)) return Found;
		}
	}
	if (HostLayer.IsValid())
	{
		if (const auto* PropMap = HostLayer->Properties.Find(OwnerKey))
		{
			if (const asSSharedPropertyEntry* Found = PropMap->Find(PropName)) return Found;
		}
	}
	return nullptr;
}

bool asCSharedSymbolIndexSnapshot::HasProperty(const asSStableKey& OwnerKey, const FString& PropName) const
{
	return FindProperty(OwnerKey, PropName) != nullptr;
}

const TArray<asSSharedCallableEntry>* asCSharedSymbolIndexSnapshot::FindHostCallables(const FString& QualifiedName) const
{
	return HostLayer.IsValid() ? HostLayer->Callables.Find(QualifiedName) : nullptr;
}

const TArray<asSSharedCallableEntry>* asCSharedSymbolIndexSnapshot::FindScriptCallables(const FString& QualifiedName) const
{
	return ScriptLayer.IsValid() ? ScriptLayer->Callables.Find(QualifiedName) : nullptr;
}

bool asCSharedSymbolIndexSnapshot::HasCallablesForOwner(const asSStableKey& OwnerKey) const
{
	if (OwnerKey.IsZero()) return false;
	if (ScriptLayer.IsValid() && ScriptLayer->CallableOwners.Contains(OwnerKey)) return true;
	if (HostLayer.IsValid() && HostLayer->CallableOwners.Contains(OwnerKey)) return true;
	return false;
}

const TArray<asSSharedGlobalEntry>* asCSharedSymbolIndexSnapshot::FindHostGlobals(const FString& QualifiedName) const
{
	return HostLayer.IsValid() ? HostLayer->Globals.Find(QualifiedName) : nullptr;
}

const TArray<asSSharedGlobalEntry>* asCSharedSymbolIndexSnapshot::FindScriptGlobals(const FString& QualifiedName) const
{
	return ScriptLayer.IsValid() ? ScriptLayer->Globals.Find(QualifiedName) : nullptr;
}

TConstArrayView<asCDefinitions*> asCSharedSymbolIndexSnapshot::GetHostSets() const
{
	return HostLayer.IsValid() ? MakeArrayView(HostLayer->Sets) : TConstArrayView<asCDefinitions*>();
}

TConstArrayView<asCDefinitions*> asCSharedSymbolIndexSnapshot::GetScriptSets() const
{
	return ScriptLayer.IsValid() ? MakeArrayView(ScriptLayer->Sets) : TConstArrayView<asCDefinitions*>();
}

int32 asCSharedSymbolIndexSnapshot::GetIndexedScriptSetCount() const
{
	return ScriptLayer.IsValid() ? ScriptLayer->Sets.Num() : 0;
}

int32 asCSharedSymbolIndexSnapshot::GetTotalTypeCount() const
{
	int32 Total = 0;
	if (HostLayer.IsValid()) Total += HostLayer->Types.Num();
	if (ScriptLayer.IsValid()) Total += ScriptLayer->Types.Num();
	return Total;
}

asCSharedSymbolIndex::asCSharedSymbolIndex(TSharedRef<asCTypeContext, ESPMode::ThreadSafe> InTypeContext)
	: TypeContext(MoveTemp(InTypeContext))
{
}

TSharedPtr<const asCSharedSymbolIndexLayer, ESPMode::ThreadSafe> asCSharedSymbolIndex::GetOrBuildHostLayer(
	asCDefinitions* Root,
	const TArray<asCDefinitions*>& Closure,
	const asCStableIdentityRegistry& Registry)
{
	static std::mutex CacheMutex;
	static TMap<uint64, TSharedPtr<const asCSharedSymbolIndexLayer, ESPMode::ThreadSafe>> Cache;
	const uint64 RootId = Root ? Root->GetInstanceId() : 0;
	{
		std::lock_guard<std::mutex> Lock(CacheMutex);
		if (const auto* Existing = Cache.Find(RootId))
		{
			return *Existing;
		}
	}

	auto Built = MakeShared<asCSharedSymbolIndexLayer, ESPMode::ThreadSafe>();
	// HostProcess indexing only reads Registry (no codec hydration occurs on HostProcess).
	if (!PopulateLayerFromClosure(*Built, nullptr, Closure, const_cast<asCStableIdentityRegistry&>(Registry), /*bAllowTransportOnlyHostSkip=*/ true))
	{
		return nullptr;
	}

	std::lock_guard<std::mutex> Lock(CacheMutex);
	if (const auto* Existing = Cache.Find(RootId))
	{
		return *Existing;
	}
	Cache.Add(RootId, Built);
	return Built;
}

bool asCSharedSymbolIndex::SetHostDefinitions(asCDefinitions* HostRoot)
{
	if (!HostRoot) return false;
	TArray<asCDefinitions*> Closure;
	TSet<const asCDefinitions*> Visited;
	TFunction<bool(asCDefinitions*)> Visit = [&](asCDefinitions* Item) -> bool
	{
		if (!Item || !Item->IsFrozen() || !Item->GetIdentityContext()
			|| (!Item->IsRestoredFromVerifiedCodec()
				&& !TypeContext->GetIdentityRegistry().IsBasedOn(Item->GetIdentityContext()->GetIdentityRegistry())))
		{
			return false;
		}
		if (Item->GetOptions().Kind != asETypeInfoKind::HostProcess && !Item->ValidateFrozenDefinitions())
		{
			return false;
		}
		if (Visited.Contains(Item)) return true;
		Visited.Add(Item);
		for (asCDefinitions* Dependency : Item->GetDependencies())
		{
			if (!Visit(Dependency)) return false;
		}
		Closure.Add(Item);
		return true;
	};
	if (!Visit(HostRoot)) return false;

	TSharedPtr<const asCSharedSymbolIndexLayer, ESPMode::ThreadSafe> Layer;
	if (HostRoot->GetOptions().Kind == asETypeInfoKind::HostProcess)
	{
		Layer = GetOrBuildHostLayer(HostRoot, Closure, TypeContext->GetIdentityRegistry());
	}
	else
	{
		auto CustomLayer = MakeShared<asCSharedSymbolIndexLayer, ESPMode::ThreadSafe>();
		if (!PopulateLayerFromClosure(*CustomLayer, nullptr, Closure, TypeContext->GetIdentityRegistry(), /*bAllowTransportOnlyHostSkip=*/ false))
		{
			return false;
		}
		Layer = MoveTemp(CustomLayer);
	}
	if (!Layer.IsValid()) return false;
	HostLayer = MoveTemp(Layer);
	return true;
}

asCSharedSymbolIndexLayer& asCSharedSymbolIndex::EnsureMutableScriptLayer()
{
	if (!ScriptLayer.IsValid())
	{
		ScriptLayer = MakeShared<asCSharedSymbolIndexLayer, ESPMode::ThreadSafe>();
	}
	else if (!ScriptLayer.IsUnique())
	{
		// Copy-on-write: previous snapshots keep their immutable ScriptLayer intact.
		ScriptLayer = MakeShared<asCSharedSymbolIndexLayer, ESPMode::ThreadSafe>(*ScriptLayer);
	}
	return *ScriptLayer;
}

bool asCSharedSymbolIndex::IndexDefinitionsIntoLayer(
	asCSharedSymbolIndexLayer& TargetLayer,
	const asCSharedSymbolIndexLayer* ConflictLayer,
	const TArray<asCDefinitions*>& Closure,
	bool bAllowTransportOnlyHostSkip)
{
	return PopulateLayerFromClosure(
		TargetLayer,
		ConflictLayer,
		Closure,
		TypeContext->GetIdentityRegistry(),
		bAllowTransportOnlyHostSkip);
}

bool asCSharedSymbolIndex::AppendDefinitions(asCDefinitions* Set, const TSet<const asCDefinitions*>* ExcludedSets)
{
	if (!Set) return false;
	if (ExcludedSets && ExcludedSets->Contains(Set)) return true;
	if (HostLayer.IsValid() && HostLayer->SetLookup.Contains(Set)) return true;
	if (ScriptLayer.IsValid() && ScriptLayer->SetLookup.Contains(Set)) return true;

	TArray<asCDefinitions*> Closure;
	TSet<const asCDefinitions*> Visited;
	TFunction<bool(asCDefinitions*)> Visit = [&](asCDefinitions* Item) -> bool
	{
		if (ExcludedSets && ExcludedSets->Contains(Item)) return true;
		if (!Item || !Item->IsFrozen() || !Item->GetIdentityContext()
			|| (!Item->IsRestoredFromVerifiedCodec()
				&& !TypeContext->GetIdentityRegistry().IsBasedOn(Item->GetIdentityContext()->GetIdentityRegistry())))
		{
			return false;
		}
		if (HostLayer.IsValid() && HostLayer->SetLookup.Contains(Item)) return true;
		if (ScriptLayer.IsValid() && ScriptLayer->SetLookup.Contains(Item)) return true;
		if (Visited.Contains(Item)) return true;
		if (Item->GetOptions().Kind != asETypeInfoKind::HostProcess && !Item->ValidateFrozenDefinitions())
		{
			return false;
		}
		Visited.Add(Item);
		for (asCDefinitions* Dependency : Item->GetDependencies())
		{
			if (!Visit(Dependency)) return false;
		}
		Closure.Add(Item);
		return true;
	};
	if (!Visit(Set)) return false;
	if (Closure.IsEmpty()) return true;

	asCSharedSymbolIndexLayer& MutableScript = EnsureMutableScriptLayer();
	if (!IndexDefinitionsIntoLayer(MutableScript, HostLayer.Get(), Closure, /*bAllowTransportOnlyHostSkip=*/ false))
	{
		return false;
	}
	IndexedSetOperations += Closure.Num();
	return true;
}

bool asCSharedSymbolIndex::AppendDefinitionsBatch(TConstArrayView<asCDefinitions*> Sets, const TSet<const asCDefinitions*>* ExcludedSets)
{
	for (asCDefinitions* Set : Sets)
	{
		if (!AppendDefinitions(Set, ExcludedSets))
		{
			return false;
		}
	}
	return true;
}

TSharedRef<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> asCSharedSymbolIndex::FreezeSnapshot() const
{
	return MakeShared<asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe>(
		TypeContext,
		HostLayer,
		ScriptLayer);
}

bool asCSharedSymbolIndex::RebuildWithout(
	const TSet<asCDefinitions*>& RetiredSets,
	TConstArrayView<asCDefinitions*> ReplacementSets)
{
	TArray<asCDefinitions*> RetainedSets;
	if (ScriptLayer.IsValid())
	{
		RetainedSets.Reserve(ScriptLayer->Sets.Num());
		for (asCDefinitions* Existing : ScriptLayer->Sets)
		{
			if (Existing && !RetiredSets.Contains(Existing))
			{
				RetainedSets.Add(Existing);
			}
		}
	}

	auto FreshLayer = MakeShared<asCSharedSymbolIndexLayer, ESPMode::ThreadSafe>();
	if (!RetainedSets.IsEmpty())
	{
		if (!IndexDefinitionsIntoLayer(*FreshLayer, HostLayer.Get(), RetainedSets, /*bAllowTransportOnlyHostSkip=*/ false))
		{
			return false;
		}
		IndexedSetOperations += RetainedSets.Num();
	}

	TSharedPtr<asCSharedSymbolIndexLayer, ESPMode::ThreadSafe> PreviousLayer = ScriptLayer;
	ScriptLayer = MoveTemp(FreshLayer);
	if (!ReplacementSets.IsEmpty() && !AppendDefinitionsBatch(ReplacementSets))
	{
		ScriptLayer = MoveTemp(PreviousLayer);
		return false;
	}
	return true;
}

int32 asCSharedSymbolIndex::GetIndexedScriptSetCount() const
{
	return ScriptLayer.IsValid() ? ScriptLayer->Sets.Num() : 0;
}

END_AS_NAMESPACE
