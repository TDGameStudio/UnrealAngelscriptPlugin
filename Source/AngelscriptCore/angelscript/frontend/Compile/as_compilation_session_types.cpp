#include "frontend/Compile/as_compilation_session.h"
#include "frontend/AST/as_ast_cast.h"
#include "frontend/AST/as_type.h"
#include "as_definitions.h"
#include "as_definitions_codec.h"
#include "as_scriptfunction.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_typeinfo.h"
#include "as_namespace.h"
#include "Containers/Set.h"

BEGIN_AS_NAMESPACE
namespace asCallAssessment { asCQualType QualTypeFromHost(asCASTContext& Context, const asCDataType& Type); }
namespace
{
	asCFunctionType* FrozenCallableSignature(asCASTContext& Context, const asCScriptFunction& Function)
	{
		auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
		const asCQualType Return = asCallAssessment::QualTypeFromHost(Context, Function.returnType);
		asSStableTypeUseDescriptor Signature;
		Signature.Kind = asETypeUseKind::Callable;
		if (!Return.IsValid() || Return.GetStableIdentity(Registry, Signature.ReturnType) != asETypeIdentityStatus::Succeeded) return nullptr;
		TArray<asCQualType> Types;
		TArray<asEParameterPassingMode> Modes;
		for (asUINT Index = 0; Index < Function.parameterTypes.GetLength(); ++Index)
		{
			const asCQualType Type = asCallAssessment::QualTypeFromHost(Context, Function.parameterTypes[Index]);
			asSStableParameter Parameter;
			if (!Type.IsValid() || Type.GetStableIdentity(Registry, Parameter.Type) != asETypeIdentityStatus::Succeeded) return nullptr;
			const asETypeModifiers Flags = Function.inOutFlags[Index];
			Parameter.PassingMode = Flags == asTM_INREF ? asEParameterPassingMode::In
				: Flags == asTM_OUTREF ? asEParameterPassingMode::Out
				: Flags == asTM_INOUTREF ? asEParameterPassingMode::InOut : asEParameterPassingMode::Value;
			Signature.Parameters.Add(Parameter); Types.Add(Type); Modes.Add(Parameter.PassingMode);
		}
		asSStableKey Key;
		if (Registry.InternTypeUse(Signature, Key) != asETypeIdentityStatus::Succeeded) return nullptr;
		return Context.GetFunctionType(Return, MoveTemp(Types), Key, MoveTemp(Modes));
	}
}
void asCCompilationSession::RecordReferencedExternalDefinitionUnlocked(asCDefinitions* Set) const
{
	if (!Set || ReferencedExternalDefinitionSet.Contains(Set)) return;
	ReferencedExternalDefinitionSet.Add(Set);
	ReferencedExternalDefinitions.Add(Set);
}

bool asCCompilationSession::AttachSharedSymbolIndex(TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> Snapshot)
{
	if (Phase != asECompilationPhase::Collecting || !Snapshot.IsValid()) return false;
	std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
	if (SharedSymbolIndex.IsValid()) return SharedSymbolIndex.Get() == Snapshot.Get();

	auto& ActiveRegistry = Context.GetTypeContext()->GetIdentityRegistry();
	if (const asCTypeContext* IndexContext = Snapshot->GetTypeContext();
		IndexContext && IndexContext != &Context.GetTypeContext().Get())
	{
		if (!ActiveRegistry.IsBasedOn(IndexContext->GetIdentityRegistry()))
		{
			return false;
		}
		if (const auto& ScriptLayer = Snapshot->GetScriptLayer(); ScriptLayer.IsValid())
		{
			for (asCDefinitions* CodecSet : ScriptLayer->CodecRestoredSets)
			{
				if (CodecSet && CodecSet->IsRestoredFromVerifiedCodec())
				{
					asCDefinitionsCodec::HydrateVerifiedIdentityRegistry(*CodecSet, ActiveRegistry);
				}
			}
		}
	}

	SharedSymbolIndex = MoveTemp(Snapshot);
	for (asCDefinitions* HostSet : SharedSymbolIndex->GetHostSets())
	{
		RecordReferencedExternalDefinitionUnlocked(HostSet);
	}
	return true;
}

bool asCCompilationSession::RefreshSharedSymbolIndex(TSharedPtr<const asCSharedSymbolIndexSnapshot, ESPMode::ThreadSafe> Snapshot)
{
	if (!Snapshot.IsValid()) return false;
	if (Phase != asECompilationPhase::Collecting
		&& Phase != asECompilationPhase::DeclarationsCollected
		&& Phase != asECompilationPhase::DeclarationsResolved)
	{
		return false;
	}
	std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
	if (SharedSymbolIndex.Get() == Snapshot.Get()) return true;

	auto& ActiveRegistry = Context.GetTypeContext()->GetIdentityRegistry();
	if (const asCTypeContext* IndexContext = Snapshot->GetTypeContext();
		IndexContext && IndexContext != &Context.GetTypeContext().Get())
	{
		if (!ActiveRegistry.IsBasedOn(IndexContext->GetIdentityRegistry()))
		{
			return false;
		}
		if (const auto& ScriptLayer = Snapshot->GetScriptLayer(); ScriptLayer.IsValid())
		{
			for (asCDefinitions* CodecSet : ScriptLayer->CodecRestoredSets)
			{
				if (CodecSet && CodecSet->IsRestoredFromVerifiedCodec())
				{
					asCDefinitionsCodec::HydrateVerifiedIdentityRegistry(*CodecSet, ActiveRegistry);
				}
			}
		}
	}

	SharedSymbolIndex = MoveTemp(Snapshot);
	// Clear lazily materialized lookup caches (keeping ExternalCallableStorage alive so no prior views dangle).
	for (const FString& Name : MaterializedSharedCallableNames)
	{
		ExternalCallables.Remove(Name);
	}
	MaterializedSharedCallableNames.Reset();
	DeclaredNativeTemplateInstances.Reset();
	ExternalProperties.Reset();
	for (asCDefinitions* HostSet : SharedSymbolIndex->GetHostSets())
	{
		RecordReferencedExternalDefinitionUnlocked(HostSet);
	}
	return true;
}

asCTypeInfo* asCCompilationSession::FindExternalTypeInfo(const asSStableKey& Key) const
{
	std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
	if (SharedSymbolIndex.IsValid())
	{
		if (const asSSharedTypeEntry* Entry = SharedSymbolIndex->FindTypeByKey(Key);
			Entry && Entry->Set != FrozenDefinitions)
		{
			RecordReferencedExternalDefinitionUnlocked(Entry->Set);
			return Entry->TypeInfo;
		}
	}
	if (FrozenHostLayer.IsValid())
	{
		if (const asSSharedTypeEntry* Entry = FrozenHostLayer->TypesByKey.Find(Key))
		{
			return Entry->TypeInfo;
		}
	}
	for (asCDefinitions* Set : ExternalDefinitions)
	{
		if (asCTypeInfo* Info = Set->FindType(Key)) return Info;
	}
	return nullptr;
}

TArray<asCDefinitions*> asCCompilationSession::GetExternalDefinitionDependencies() const
{
	std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
	if (!SharedSymbolIndex.IsValid())
	{
		return ExternalDefinitions;
	}
	TArray<asCDefinitions*> Result = ReferencedExternalDefinitions;
	for (asCDefinitions* Direct : ExternalDefinitions)
	{
		if (Direct && !ReferencedExternalDefinitionSet.Contains(Direct))
		{
			Result.Add(Direct);
		}
	}
	return Result;
}

int32 asCCompilationSession::GetMaterializedExternalTypeCount() const
{
	std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
	return ExternalTypes.Num();
}

int32 asCCompilationSession::GetMaterializedExternalCallableNameCount() const
{
	std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
	return MaterializedSharedCallableNames.Num();
}

int32 asCCompilationSession::GetReferencedExternalDefinitionCount() const
{
	std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
	return ReferencedExternalDefinitions.Num();
}

bool asCCompilationSession::RetainNativeTemplateDependencies(asCDefinitions& Definitions) const
{
	std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
	for (const auto& Graph : GeneratedExternalDefinitions)
		if (Definitions.RetainNativeResource(MakeShared<asCDefinitionGraphLease, ESPMode::ThreadSafe>(Graph)) != asEDefinitionResult::Succeeded) return false;
	return true;
}

bool asCCompilationSession::AdoptBodyNativeTemplateDependencies(asCDefinitions& Definitions) const
{
	std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
	for (const auto& Graph : GeneratedExternalDefinitions)
	{
		if (Definitions.AdoptBodyNativeTemplateDependency(Graph) != asEDefinitionResult::Succeeded)
		{
			return false;
		}
	}
	return true;
}

bool asCCompilationSession::EnsureNativeTemplateInstance(const asCGenericType& Generic)
{
	if (Phase == asECompilationPhase::BodiesAnalyzed || Phase == asECompilationPhase::ASTVerified || Phase == asECompilationPhase::Failed) return true;
	const auto* Nominal = dyn_cast<asCNominalType>(Generic.GetTemplateType());
	if (!Nominal) return true;
	auto Find = [&](const asSStableKey& Key) -> asCTypeInfo*
	{
		std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
		if (SharedSymbolIndex.IsValid())
		{
			if (const asSSharedTypeEntry* Entry = SharedSymbolIndex->FindTypeByKey(Key);
				Entry && Entry->Set != FrozenDefinitions)
			{
				RecordReferencedExternalDefinitionUnlocked(Entry->Set);
				return Entry->TypeInfo;
			}
		}
		if (FrozenHostLayer.IsValid())
		{
			if (const asSSharedTypeEntry* Entry = FrozenHostLayer->TypesByKey.Find(Key))
			{
				return Entry->TypeInfo;
			}
		}
		for (asCDefinitions* Set : ExternalDefinitions)
			if (asCTypeInfo* Info = Set->FindType(Key)) return Info;
		return nullptr;
	};
	auto DescribeLocally = [&]() -> bool
	{
		asCObjectType* TemplateObj = CastToObjectType(Find(Nominal->GetDeclarationIdentity()));
		if (TemplateObj && TemplateObj->GetDefinitions()->HasNativeTemplateFactory(*TemplateObj))
		{
			std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
			if (!DeclaredNativeTemplateInstances.Contains(Generic.GetStableIdentity()))
			{
				TArray<asSExternalCallable> Declarations;
				if (!TemplateObj->GetDefinitions()->DescribeNativeTemplate(Context, *TemplateObj, Generic, Declarations)) return false;
				TMap<FString, TArray<asSExternalCallable>> Grouped;
				for (auto& Declaration : Declarations) Grouped.FindOrAdd(Declaration.QualifiedName).Add(MoveTemp(Declaration));
				for (auto& Pair : Grouped)
				{
					TArray<asSExternalCallable> Combined;
					if (const auto* Existing = ExternalCallables.Find(Pair.Key)) Combined.Append(**Existing);
					Combined.Append(MoveTemp(Pair.Value));
					auto Storage = MakeShared<const TArray<asSExternalCallable>, ESPMode::ThreadSafe>(MoveTemp(Combined));
					ExternalCallables.Add(Pair.Key, Storage); ExternalCallableStorage.Add(MoveTemp(Storage));
				}
				DeclaredNativeTemplateInstances.Add(Generic.GetStableIdentity());
			}
		}
		return true;
	};
	if (Find(Generic.GetStableIdentity()))
	{
		bool bNeedsLocalDescribe = false;
		{
			std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
			if (SharedSymbolIndex.IsValid() && !SharedSymbolIndex->HasCallablesForOwner(Generic.GetStableIdentity()))
			{
				bool bInLocalExternalDefs = false;
				for (asCDefinitions* Set : ExternalDefinitions)
				{
					if (Set && Set->FindType(Generic.GetStableIdentity()))
					{
						bInLocalExternalDefs = true;
						break;
					}
				}
				bNeedsLocalDescribe = !bInLocalExternalDefs;
			}
		}
		return bNeedsLocalDescribe ? DescribeLocally() : true;
	}
	// If already materialized inside our own Phase 1B FrozenDefinitions, describe its methods
	// locally for Sema (bytecode emitter already sees it in FrozenDefinitions).
	if (FrozenDefinitions && FrozenDefinitions->FindType(Generic.GetStableIdentity()))
	{
		return DescribeLocally();
	}
	asCObjectType* Template = CastToObjectType(Find(Nominal->GetDeclarationIdentity()));
	if (!Template || !Template->GetDefinitions()->HasNativeTemplateFactory(*Template)) return true;
	TArray<asCDataType> Arguments;
	for (const asCQualType& Argument : Generic.GetArguments())
	{
		asCDataType Type;
		if (const auto* Builtin = dyn_cast<asCBuiltinType>(Argument.GetType()))
		{
			eTokenType Token = ttUnrecognizedToken;
			switch (Builtin->GetPrimitive())
			{
			case asEPrimitiveType::Bool: Token = ttBool; break;
			case asEPrimitiveType::Int8: Token = ttInt8; break;
			case asEPrimitiveType::Int16: Token = ttInt16; break;
			case asEPrimitiveType::Int32: Token = ttInt; break;
			case asEPrimitiveType::Int64: Token = ttInt64; break;
			case asEPrimitiveType::UInt8: Token = ttUInt8; break;
			case asEPrimitiveType::UInt16: Token = ttUInt16; break;
			case asEPrimitiveType::UInt32: Token = ttUInt; break;
			case asEPrimitiveType::UInt64: Token = ttUInt64; break;
			case asEPrimitiveType::Float32: Token = ttFloat32; break;
			case asEPrimitiveType::Float64: Token = ttFloat64; break;
			default: return true;
			}
			Type = Template->GetDefinitions()->Primitive(Token);
		}
		else
		{
			const auto* Decl = dyn_cast<asCNominalType>(Argument.GetType());
			const asSStableKey Key = Decl ? Decl->GetDeclarationIdentity() : Argument.GetType()->GetStableIdentity();
			asCTypeInfo* Info = Find(Key);
			// In two-phase declaration-first mode, body-only templates referencing a local
			// script type can materialize directly against our already-frozen Phase 1B definitions.
			if (!Info && FrozenDefinitions)
			{
				Info = FrozenDefinitions->FindType(Key);
			}
			// Current-source records acquire metadata later, at the definition barrier.
			if (!Info)
			{
				std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
				if (DeclaredNativeTemplateInstances.Contains(Generic.GetStableIdentity())) return true;
				TArray<asSExternalCallable> Declarations;
				if (!Template->GetDefinitions()->DescribeNativeTemplate(Context, *Template, Generic, Declarations)) return false;
				TMap<FString, TArray<asSExternalCallable>> Grouped;
				for (auto& Declaration : Declarations) Grouped.FindOrAdd(Declaration.QualifiedName).Add(MoveTemp(Declaration));
				for (auto& Pair : Grouped)
				{
					TArray<asSExternalCallable> Combined;
					if (const auto* Existing = ExternalCallables.Find(Pair.Key)) Combined.Append(**Existing);
					Combined.Append(MoveTemp(Pair.Value));
					auto Storage = MakeShared<const TArray<asSExternalCallable>, ESPMode::ThreadSafe>(MoveTemp(Combined));
					ExternalCallables.Add(Pair.Key, Storage); ExternalCallableStorage.Add(MoveTemp(Storage));
				}
				DeclaredNativeTemplateInstances.Add(Generic.GetStableIdentity());
				return true;
			}
			Type = asCDataType::CreateType(Info, false);
		}
		if (Argument.IsHandle() && Type.MakeHandle(true, true) < 0) return false;
		if (Argument.IsConst()) { if (Type.IsObjectHandle()) Type.MakeHandleToConst(true); else Type.MakeReadOnly(true); }
		if (Argument.IsReference()) Type.MakeReference(true);
		Type.SetMetadataNullable(Argument.IsNullable());
		Arguments.Add(Type);
	}
	asCDefinitionGraphLease Graph;
	if (Template->GetDefinitions()->MaterializeNativeTemplate(*Template, Generic.GetStableIdentity(), Arguments, Graph, Context.GetTypeContext())
		!= asEDefinitionResult::Succeeded || !Graph) return false;
	std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
	if (ExternalDefinitions.Contains(Graph.Get())) return true;
	if (!ImportExternalDefinitions(Graph.Get())) return false;
	GeneratedExternalDefinitions.Add(MoveTemp(Graph));
	return true;
}

void asCCompilationSession::BindFrozenDefinitions(const asCDefinitions* Set)
	{
		FrozenDefinitions = Set;
	}

bool asCCompilationSession::AddExternalDefinitions(asCDefinitions* Set)
	{
		if (Phase != asECompilationPhase::Collecting) return false;
		std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
		return ImportExternalDefinitions(Set);
	}

asCType* asCCompilationSession::FindExternalType(const FString& Name) const
	{
		std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
		if (asCType* const* Found = ExternalTypes.Find(Name)) return *Found;

		const asSSharedTypeEntry* SharedEntry = nullptr;
		if (SharedSymbolIndex.IsValid())
		{
			SharedEntry = SharedSymbolIndex->FindType(Name);
			if (SharedEntry && SharedEntry->Set == FrozenDefinitions)
			{
				SharedEntry = nullptr;
			}
		}
		else if (FrozenHostLayer.IsValid())
		{
			SharedEntry = FrozenHostLayer->Types.Find(Name);
		}

		if (SharedEntry)
		{
			RecordReferencedExternalDefinitionUnlocked(SharedEntry->Set);
			asSStableTypeUseDescriptor Use;
			Use.Kind = asETypeUseKind::Nominal;
			Use.Declaration = SharedEntry->DeclKey;
			asSStableKey TypeUseKey;
			if (Context.GetTypeContext()->GetIdentityRegistry().InternTypeUse(Use, TypeUseKey) != asETypeIdentityStatus::Succeeded)
			{
				return nullptr;
			}
			asCType* Resolved = Context.GetNominalType(SharedEntry->DeclKey, TypeUseKey);
			if (Resolved)
			{
				ExternalTypes.Add(Name, Resolved);
			}
			return Resolved;
		}
		return nullptr;
	}

asCObjectType* asCCompilationSession::FindExternalObjectUnlocked(const asSStableKey& Key) const
	{
		if (asCObjectType* Found = ExternalObjects.FindRef(Key)) return Found;
		if (SharedSymbolIndex.IsValid())
		{
			if (const asSSharedObjectEntry* Entry = SharedSymbolIndex->FindObject(Key);
				Entry && (Entry->Set != FrozenDefinitions
					|| (Entry->Object && Entry->Object->templateSubTypes.GetLength() > 0)))
			{
				if (Entry->Set != FrozenDefinitions)
				{
					RecordReferencedExternalDefinitionUnlocked(Entry->Set);
				}
				return Entry->Object;
			}
		}
		if (FrozenHostLayer.IsValid())
		{
			if (const asSSharedObjectEntry* Entry = FrozenHostLayer->Objects.Find(Key))
			{
				return Entry->Object;
			}
		}
		return nullptr;
	}

asCObjectType* asCCompilationSession::FindExternalObject(const asSStableKey& Key) const
	{
		std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
		return FindExternalObjectUnlocked(Key);
	}

bool asCCompilationSession::ImportExternalDefinitions(asCDefinitions* Set)
	{
		if (!Set) return false;
		if (ExternalDefinitions.Contains(Set) || (SharedSymbolIndex.IsValid() && SharedSymbolIndex->ContainsDefinitions(Set))) return true;
		TArray<asCDefinitions*> Closure;
		TSet<const asCDefinitions*> Visited;
		TFunction<bool(asCDefinitions*)> Visit = [&](asCDefinitions* Item)
		{
			if (!Item || !Item->IsFrozen() || !Item->GetIdentityContext() ||
				(!Item->IsRestoredFromVerifiedCodec() &&
				 !Context.GetTypeContext()->GetIdentityRegistry().IsBasedOn(Item->GetIdentityContext()->GetIdentityRegistry()))) return false;
			if (Item->GetOptions().Kind != asETypeInfoKind::HostProcess && !Item->ValidateFrozenDefinitions()) return false;
			if (Visited.Contains(Item) || ExternalDefinitions.Contains(Item)
				|| (SharedSymbolIndex.IsValid() && SharedSymbolIndex->ContainsDefinitions(Item))) return true;
			Visited.Add(Item);
			for (asCDefinitions* Dependency : Item->GetDependencies()) if (!Visit(Dependency)) return false;
			Closure.Add(Item);
			return true;
		};
		if (!Visit(Set)) return false;

		// Fast path: reuse a process-wide immutable index for the frozen UE HostProcess graph
		// and materialize AST types & callable signatures lazily only for referenced symbols.
		if (!SharedSymbolIndex.IsValid()
			&& !FrozenHostLayer.IsValid()
			&& ExternalDefinitions.IsEmpty()
			&& Set->GetOptions().Kind == asETypeInfoKind::HostProcess
			&& (Set->GetTypes().Num() + Set->GetFunctions().Num()) >= 1000)
		{
			auto& ActiveRegistry = Context.GetTypeContext()->GetIdentityRegistry();
			if (auto Cached = asCSharedSymbolIndex::GetOrBuildHostLayer(Set, Closure, ActiveRegistry))
			{
				FrozenHostLayer = MoveTemp(Cached);
				ExternalDefinitions.Append(FrozenHostLayer->Sets);
				return true;
			}
		}

		TMap<FString, asCType*> Added;
		TMap<FString, asSExternalGlobal> AddedConstants;
		auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();

		// Hydrate identity registry entries for cached definitions restored via asCDefinitionsCodec,
		// since their decoded child TypeContext is distinct from this compilation session's TypeContext.
		for (asCDefinitions* Item : Closure)
		{
			if (Item && Item->IsRestoredFromVerifiedCodec())
			{
				asCDefinitionsCodec::HydrateVerifiedIdentityRegistry(*Item, Registry);
			}
		}
		for (const auto& Item : Closure)
		for (const asCTypeInfo* Type : Item->GetTypes())
		{
			asSNominalTypeDescriptor Decl;
			if (Registry.ResolveNominalType(Type->GetStableKey(), Decl) != asETypeIdentityStatus::Succeeded) continue;
			TArray<FString> Parts = Decl.NamespacePath;
			TArray<FString> Owners;
			asSStableKey Owner = Decl.Owner;
			for (int32 Depth = 0; !Owner.IsZero(); ++Depth)
			{
				asSNominalTypeDescriptor Parent;
				if (Depth >= 64 || Registry.ResolveNominalType(Owner, Parent) != asETypeIdentityStatus::Succeeded) return false;
				Owners.Insert(Parent.Name, 0); Owner = Parent.Owner;
			}
			Parts.Append(Owners); Parts.Add(Decl.Name);
			const FString Name = FString::Join(Parts, TEXT("::"));
			if (Added.Contains(Name) || ExternalTypes.Contains(Name)
				|| (SharedSymbolIndex.IsValid() && SharedSymbolIndex->FindType(Name) != nullptr)
				|| (FrozenHostLayer.IsValid() && FrozenHostLayer->Types.Contains(Name))) return false;
			asSStableTypeUseDescriptor Use;
			Use.Kind = asETypeUseKind::Nominal; Use.Declaration = Type->GetStableKey();
			asSStableKey Key;
			if (Registry.InternTypeUse(Use, Key) != asETypeIdentityStatus::Succeeded) return false;
			asCType* Resolved = Context.GetNominalType(Use.Declaration, Key);
			if (!Resolved) return false;
			Added.Add(Name, Resolved);
			if (Type->GetFlags() & asOBJ_ENUM)
			{
				const auto* Enum = static_cast<const asCEnumType*>(Type);
				for (asUINT Index = 0; Index < Enum->GetEnumValueCount(); ++Index)
				{
					const char* ValueName = Enum->GetEnumValueByIndex(Index, nullptr);
					if (!ValueName) return false;
					asSDeclarationIdentityDescriptor Identity; Identity.StableScope = Decl.StableScope;
					Identity.Owner = Enum->GetStableKey(); Identity.Kind = asEDeclarationIdentityKind::EnumConstant;
					Identity.Name = UTF8_TO_TCHAR(ValueName);
					asSExternalGlobal Constant; Constant.Enum = Enum; Constant.EnumIndex = Index;
					if (Registry.InternDeclaration(Identity, Constant.EnumIdentity) != asETypeIdentityStatus::Succeeded) return false;
					AddedConstants.Add(Name + TEXT("::") + Identity.Name, Constant);
				}
			}
		}
		TMap<FString, TArray<asSExternalCallable>> Callables;
		for (const auto& Item : Closure)
		{
			for (asCScriptFunction* Function : Item->GetFunctions())
			{
				if (!Function || Function->IsMetadataCallableSignature() || Function->name.GetLength() == 0) continue;
				asSFunctionIdentityDescriptor Descriptor;
				if (Registry.ResolveFunction(Function->GetStableKey(), Descriptor) != asETypeIdentityStatus::Succeeded)
				{
					bool bResolvedFromItem = false;
					if (Item->GetIdentityContext())
					{
						if (Item->GetIdentityContext()->GetIdentityRegistry().ResolveFunction(Function->GetStableKey(), Descriptor) == asETypeIdentityStatus::Succeeded
							&& Registry.RegisterVerifiedFunctionKey(Function->GetStableKey(), Descriptor) == asETypeIdentityStatus::Succeeded)
						{
							bResolvedFromItem = true;
						}
					}
					if (!bResolvedFromItem)
					{
						// Transport-only Host bindings have no source declaration identity.
						if (Item->GetOptions().Kind == asETypeInfoKind::HostProcess) continue;
						return false;
					}
				}
				asCFunctionType* Signature = FrozenCallableSignature(Context, *Function);
				if (!Signature)
				{
					if (Item->GetOptions().Kind == asETypeInfoKind::HostProcess) continue;
					return false;
				}
				asSExternalCallable Callable;
				Callable.Signature = Signature;
				Callable.Key = Function->GetStableKey();
				Callable.Function = Function;
				Callable.OwnerKey = Descriptor.Owner;
				Callable.Set = Item;
				Callable.bConstMethod = Function->IsReadOnly();
				FString Name = UTF8_TO_TCHAR(Function->name.AddressOf());
				FString Qualified = Name;
				if (Function->nameSpace && Function->nameSpace->name.GetLength() > 0)
					Qualified = FString(UTF8_TO_TCHAR(Function->nameSpace->name.AddressOf())) + TEXT("::") + Name;
				if (Function->objectType)
					Qualified = FString(UTF8_TO_TCHAR(Function->objectType->name.AddressOf())) + TEXT("::") + Name;
				Callable.QualifiedName = Qualified;
				Callables.FindOrAdd(Qualified).Add(Callable);
			}
		}
		for (asCDefinitions* Item : Closure)
			for (asCTypeInfo* Info : Item->GetTypes())
			{
				asCObjectType* Object = CastToObjectType(Info);
				if (!Object || Object->GetStableKey().IsZero()) continue;
				FString OwnerStableScope;
				asSNominalTypeDescriptor Owner;
				if (Registry.ResolveNominalType(Object->GetStableKey(), Owner) == asETypeIdentityStatus::Succeeded)
				{
					OwnerStableScope = Owner.StableScope;
				}
				else if (Object->templateSubTypes.GetLength() > 0)
				{
					OwnerStableScope = TEXT("host");
				}
				else
				{
					continue;
				}
				ExternalObjects.Add(Object->GetStableKey(), Object);
				for (asUINT Index = 0; Index < Object->localProperties.GetLength(); ++Index)
				{
					const asCObjectProperty* Property = Object->localProperties[Index];
					if (!Property) continue;
					asSDeclarationIdentityDescriptor Identity;
					Identity.StableScope = OwnerStableScope;
					Identity.Owner = Object->GetStableKey();
					Identity.Kind = asEDeclarationIdentityKind::Property;
					Identity.Name = UTF8_TO_TCHAR(Property->name.AddressOf());
					asSExternalProperty View;
					if (Registry.InternDeclaration(Identity, View.Key) != asETypeIdentityStatus::Succeeded) return false;
					View.OwnerKey = Object->GetStableKey(); View.Property = Property;
					ExternalProperties.FindOrAdd(View.OwnerKey).Add(Identity.Name, View);
				}
			}
		for (asCDefinitions* Item : Closure)
			for (const asCGlobalProperty* Global : Item->GetGlobals())
			{
				asSDeclarationIdentityDescriptor Identity;
				if (!Global || Registry.ResolveDeclaration(Global->GetStableKey(), Identity) != asETypeIdentityStatus::Succeeded
					|| Identity.Kind != asEDeclarationIdentityKind::GlobalVariable) continue;
				FString Name = UTF8_TO_TCHAR(Global->name.AddressOf());
				if (Global->nameSpace && Global->nameSpace->name.GetLength() > 0)
					Name = FString(UTF8_TO_TCHAR(Global->nameSpace->name.AddressOf())) + TEXT("::") + Name;
				ExternalGlobals.FindOrAdd(Name).AddUnique(Global);
			}
		ExternalTypes.Append(Added);
		ExternalEnumConstants.Append(AddedConstants);
		ExternalDefinitions.Append(Closure);
		for (auto& Pair : Callables)
		{
			TArray<asSExternalCallable> Combined;
			if (const auto* Existing = ExternalCallables.Find(Pair.Key)) Combined.Append(**Existing);
			Combined.Append(MoveTemp(Pair.Value));
			auto Storage = MakeShared<const TArray<asSExternalCallable>, ESPMode::ThreadSafe>(MoveTemp(Combined));
			ExternalCallables.Add(Pair.Key, Storage);
			ExternalCallableStorage.Add(MoveTemp(Storage));
		}
		return true;
	}

	void asCCompilationSession::MaterializeExternalCallablesUnlocked(const FString& Name) const
	{
		if ((!SharedSymbolIndex.IsValid() && !FrozenHostLayer.IsValid()) || MaterializedSharedCallableNames.Contains(Name))
		{
			return;
		}
		MaterializedSharedCallableNames.Add(Name);

		const TArray<asSSharedCallableEntry>* HostEntries = SharedSymbolIndex.IsValid()
			? SharedSymbolIndex->FindHostCallables(Name)
			: (FrozenHostLayer.IsValid() ? FrozenHostLayer->Callables.Find(Name) : nullptr);
		const TArray<asSSharedCallableEntry>* ScriptEntries = SharedSymbolIndex.IsValid()
			? SharedSymbolIndex->FindScriptCallables(Name)
			: nullptr;

		if (!HostEntries && !ScriptEntries)
		{
			return;
		}

		TArray<asSExternalCallable> Combined;
		if (const auto* Existing = ExternalCallables.Find(Name)) Combined.Append(**Existing);
		Combined.Reserve(Combined.Num()
			+ (HostEntries ? HostEntries->Num() : 0)
			+ (ScriptEntries ? ScriptEntries->Num() : 0));

		auto AppendEntries = [&](const TArray<asSSharedCallableEntry>* Entries)
		{
			if (!Entries) return;
			for (const asSSharedCallableEntry& Entry : *Entries)
			{
				const bool bOwnNativeTemplateInstance =
					Entry.Set == FrozenDefinitions
					&& Entry.Function
					&& Entry.Function->objectType
					&& Entry.Function->objectType->templateSubTypes.GetLength() > 0;
				if (Entry.Set == FrozenDefinitions && !bOwnNativeTemplateInstance) continue;
				asCFunctionType* Signature = FrozenCallableSignature(Context, *Entry.Function);
				if (!Signature) continue;
				if (Entry.Set && Entry.Set->GetIdentityContext())
				{
					auto& ActiveRegistry = Context.GetTypeContext()->GetIdentityRegistry();
					asSFunctionIdentityDescriptor Desc;
					if (ActiveRegistry.ResolveFunction(Entry.Key, Desc) != asETypeIdentityStatus::Succeeded
						&& Entry.Set->GetIdentityContext()->GetIdentityRegistry().ResolveFunction(Entry.Key, Desc) == asETypeIdentityStatus::Succeeded)
					{
						ActiveRegistry.RegisterVerifiedFunctionKey(Entry.Key, Desc);
					}
				}
				if (SharedSymbolIndex.IsValid() && Entry.Set != FrozenDefinitions)
				{
					RecordReferencedExternalDefinitionUnlocked(Entry.Set);
				}
				asSExternalCallable Callable;
				Callable.Signature = Signature;
				Callable.Key = Entry.Key;
				Callable.Function = Entry.Function;
				Callable.OwnerKey = Entry.OwnerKey;
				Callable.Set = Entry.Set;
				Callable.bConstMethod = Entry.bConstMethod;
				Callable.QualifiedName = Entry.QualifiedName;
				Combined.Add(MoveTemp(Callable));
			}
		};
		AppendEntries(HostEntries);
		AppendEntries(ScriptEntries);

		if (!Combined.IsEmpty())
		{
			auto Storage = MakeShared<const TArray<asSExternalCallable>, ESPMode::ThreadSafe>(MoveTemp(Combined));
			ExternalCallables.Add(Name, Storage);
			ExternalCallableStorage.Add(MoveTemp(Storage));
		}
	}

	TConstArrayView<asSExternalCallable> asCCompilationSession::FindExternalCallables(const FString& Name) const
	{
		std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
		MaterializeExternalCallablesUnlocked(Name);
		if (const auto* Found = ExternalCallables.Find(Name)) return MakeArrayView(**Found);
		return {};
	}


    TArray<asSExternalCallable> asCCompilationSession::FindExternalMemberCallables(const asSStableKey& Owner, const FString& Name) const
    {
        std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
        TArray<asSExternalCallable> Result;
        TSet<asSStableKey> Visited, Functions;
        TFunction<bool(const asSStableKey&)> Visit = [&](const asSStableKey& Key)
        {
            if (Key.IsZero() || Visited.Contains(Key)) return false;
            Visited.Add(Key);
            if (const asCRecordDecl* Record = RecordDeclarations.FindRef(Key))
            {
                // A declaration with this name hides the base overload set,
                // even when its arguments or const qualification do not match.
                if (!Record->Lookup(Name).IsEmpty()) return true;
                bool Found = false;
                for (const asCType* Base : Record->GetResolvedBases())
                    if (const auto* Nominal = dyn_cast<asCNominalType>(Base)) Found = Visit(Nominal->GetDeclarationIdentity()) || Found;
                return Found;
            }
            const asCObjectType* Object = FindExternalObjectUnlocked(Key);
            if (!Object) return false;
            bool Found = false;
            const FString Qualified = FString(UTF8_TO_TCHAR(Object->name.AddressOf())) + TEXT("::") + Name;
            MaterializeExternalCallablesUnlocked(Qualified);
            if (const auto* Candidates = ExternalCallables.Find(Qualified))
                for (const asSExternalCallable& Candidate : **Candidates)
                    if (Candidate.OwnerKey == Key)
                    {
                        Found = true;
                        if (!Functions.Contains(Candidate.Key)) { Functions.Add(Candidate.Key); Result.Add(Candidate); }
                    }
            if (Found) return true;
            if (const auto* Properties = ExternalProperties.Find(Key); Properties && Properties->Contains(Name)) return true;
            if (SharedSymbolIndex.IsValid())
                if (const asSSharedPropertyEntry* SharedProp = SharedSymbolIndex->FindProperty(Key, Name))
                {
                    RecordReferencedExternalDefinitionUnlocked(SharedProp->Set);
                    return true;
                }
            if (FrozenHostLayer.IsValid())
                if (const auto* HostProps = FrozenHostLayer->Properties.Find(Key); HostProps && HostProps->Contains(Name)) return true;
            if (Object->derivedFrom) Found = Visit(Object->derivedFrom->GetStableKey()) || Found;
            for (asUINT Index = 0; Index < Object->interfaces.GetLength(); ++Index) Found = Visit(Object->interfaces[Index]->GetStableKey()) || Found;
            return Found;
        };
        Visit(Owner);
        return Result;
    }

	asSExternalGlobal asCCompilationSession::FindExternalGlobal(const FString& Name, const asCDecl& Declaration) const
	{
		std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
		TArray<FString> Parts;
		for (const asCDeclContext* Scope = Declaration.GetDeclContext(); Scope; )
		{
			const asCDecl* Owner = Scope->GetOwnerDecl();
			if (!Owner) break;
			if (const auto* Named = dyn_cast<asCNamedDecl>(Owner); Named && !isa<asCFunctionDecl>(Owner) && !isa<asCCallableTypeDecl>(Owner))
				Parts.Insert(Named->GetName(), 0);
			Scope = Owner->GetDeclContext();
		}
		FString ScopeName = FString::Join(Parts, TEXT("::"));
		FString LookupName = Name;
		if (LookupName.StartsWith(TEXT("::"))) { LookupName.RightChopInline(2); ScopeName.Reset(); }
		for (;;)
		{
			const FString Qualified = ScopeName.IsEmpty() ? LookupName : ScopeName + TEXT("::") + LookupName;
			// Source and imported declarations share lexical precedence. An outer
			// source variable cannot hide a global in a nearer native namespace.
			if (QualifiedLookup.Contains(Qualified)) return {};
			TOptional<asSExternalGlobal> ConstantVal;
			if (const auto* LocalConst = ExternalEnumConstants.Find(Qualified))
			{
				ConstantVal = *LocalConst;
			}
			else
			{
				const asSSharedEnumEntry* SharedEnum = SharedSymbolIndex.IsValid()
					? SharedSymbolIndex->FindEnumConstant(Qualified)
					: (FrozenHostLayer.IsValid() ? FrozenHostLayer->EnumConstants.Find(Qualified) : nullptr);
				if (SharedEnum)
				{
					if (SharedSymbolIndex.IsValid())
					{
						RecordReferencedExternalDefinitionUnlocked(SharedEnum->Set);
					}
					asSDeclarationIdentityDescriptor Identity;
					Identity.StableScope = SharedEnum->StableScope;
					Identity.Owner = SharedEnum->OwnerKey;
					Identity.Kind = asEDeclarationIdentityKind::EnumConstant;
					Identity.Name = SharedEnum->ValueName;
					asSExternalGlobal Constant;
					Constant.Enum = SharedEnum->Enum;
					Constant.EnumIndex = SharedEnum->EnumIndex;
					if (Context.GetTypeContext()->GetIdentityRegistry().InternDeclaration(Identity, Constant.EnumIdentity) == asETypeIdentityStatus::Succeeded)
					{
						ConstantVal = Constant;
					}
				}
			}
			const auto* Found = ExternalGlobals.Find(Qualified);
			const TArray<asSSharedGlobalEntry>* HostFound = SharedSymbolIndex.IsValid()
				? SharedSymbolIndex->FindHostGlobals(Qualified)
				: (FrozenHostLayer.IsValid() ? FrozenHostLayer->Globals.Find(Qualified) : nullptr);
			const TArray<asSSharedGlobalEntry>* ScriptFound = SharedSymbolIndex.IsValid()
				? SharedSymbolIndex->FindScriptGlobals(Qualified)
				: nullptr;
			TArray<asSSharedGlobalEntry> FilteredScriptGlobals;
			if (ScriptFound)
			{
				for (const asSSharedGlobalEntry& E : *ScriptFound)
				{
					if (E.Set != FrozenDefinitions)
					{
						FilteredScriptGlobals.Add(E);
					}
				}
			}
			const TArray<asSSharedGlobalEntry>* EffectiveScriptFound =
				FilteredScriptGlobals.IsEmpty() ? nullptr : &FilteredScriptGlobals;
			if (Found || HostFound || EffectiveScriptFound)
			{
				if (SharedSymbolIndex.IsValid())
				{
					if (HostFound) for (const asSSharedGlobalEntry& E : *HostFound) RecordReferencedExternalDefinitionUnlocked(E.Set);
					if (EffectiveScriptFound) for (const asSSharedGlobalEntry& E : *EffectiveScriptFound) RecordReferencedExternalDefinitionUnlocked(E.Set);
				}
				const int32 Total = (Found ? Found->Num() : 0)
					+ (HostFound ? HostFound->Num() : 0)
					+ (EffectiveScriptFound ? EffectiveScriptFound->Num() : 0);
				const asCGlobalProperty* Single = nullptr;
				if (Total == 1 && !ConstantVal.IsSet())
				{
					if (Found && !Found->IsEmpty()) Single = (*Found)[0];
					else if (EffectiveScriptFound && !EffectiveScriptFound->IsEmpty()) Single = (*EffectiveScriptFound)[0].Global;
					else if (HostFound && !HostFound->IsEmpty()) Single = (*HostFound)[0].Global;
				}
				return {Single, Total != 1 || ConstantVal.IsSet()};
			}
			if (ConstantVal.IsSet()) return *ConstantVal;
			if (ScopeName.IsEmpty()) return {};
			int32 Separator = INDEX_NONE;
			if (ScopeName.FindLastChar(TEXT(':'), Separator)) ScopeName.LeftInline(FMath::Max(0, Separator - 1));
			else ScopeName.Reset();
		}
	}

	asEReferenceTypeRelation asCCompilationSession::GetReferenceTypeRelation(const asSStableKey& From, const asSStableKey& To) const
	{
		std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
		auto Ancestors = [&](const asSStableKey& Start)
		{
			TSet<asSStableKey> Result;
			TFunction<void(const asSStableKey&)> Visit = [&](const asSStableKey& Key)
			{
				if (Key.IsZero() || Result.Contains(Key)) return;
				if (const asCRecordDecl* Record = RecordDeclarations.FindRef(Key))
				{
					if (Record->GetDeclaredTypeKind() != asETypeDeclKind::Class && Record->GetDeclaredTypeKind() != asETypeDeclKind::Interface) return;
					Result.Add(Key);
					for (const asCType* Base : Record->GetResolvedBases())
						if (const auto* Nominal = dyn_cast<asCNominalType>(Base)) Visit(Nominal->GetDeclarationIdentity());
				}
				else if (const asCObjectType* Object = FindExternalObjectUnlocked(Key); Object && (Object->flags & asOBJ_REF))
				{
					Result.Add(Key);
					if (Object->derivedFrom) Visit(Object->derivedFrom->GetStableKey());
					for (asUINT Index = 0; Index < Object->interfaces.GetLength(); ++Index) Visit(Object->interfaces[Index]->GetStableKey());
				}
			};
			Visit(Start); return Result;
		};
		const auto Sources = Ancestors(From), Targets = Ancestors(To);
		if (Sources.IsEmpty() || Targets.IsEmpty()) return asEReferenceTypeRelation::Unrelated;
		if (From == To) return asEReferenceTypeRelation::Same;
		if (Sources.Contains(To)) return asEReferenceTypeRelation::Upcast;
		if (Targets.Contains(From)) return asEReferenceTypeRelation::Downcast;
		for (const auto& Key : Sources) if (Targets.Contains(Key)) return asEReferenceTypeRelation::CommonBase;
		return asEReferenceTypeRelation::Unrelated;
	}

	asQWORD asCCompilationSession::GetInheritedReferenceFlags(const asSStableKey& Identity) const
	{
		std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
		TSet<asSStableKey> Visited;
		TFunction<asQWORD(const asSStableKey&)> Resolve = [&](const asSStableKey& Key) -> asQWORD
		{
			if (Key.IsZero() || Visited.Contains(Key)) return 0;
			Visited.Add(Key);
			if (const asCRecordDecl* Record = RecordDeclarations.FindRef(Key))
			{
				if (Record->GetDeclaredTypeKind() != asETypeDeclKind::Class) return 0;
				asQWORD Flags = 0;
				for (const asCType* Base : Record->GetResolvedBases())
					if (const auto* Nominal = dyn_cast<asCNominalType>(Base)) Flags |= Resolve(Nominal->GetDeclarationIdentity());
				return Flags;
			}
			if (const asCObjectType* Object = FindExternalObjectUnlocked(Key); Object && (Object->flags & asOBJ_REF))
				return Object->flags & (asOBJ_NOCOUNT | asOBJ_IMPLICIT_HANDLE);
			return 0;
		};
		return Resolve(Identity);
	}

	asSExternalProperty asCCompilationSession::FindExternalProperty(const asSStableKey& Owner, const FString& Name) const
	{
		std::lock_guard<std::mutex> Lock(ExternalDefinitionsMutex);
		asCObjectType* Object = FindExternalObjectUnlocked(Owner);
		for (int32 Depth = 0; Object && Depth < 64; Object = Object->derivedFrom, ++Depth)
		{
			if (const auto* Properties = ExternalProperties.Find(Object->GetStableKey()))
				if (const auto* Property = Properties->Find(Name)) return *Property;
			const asSSharedPropertyEntry* SharedEntry = SharedSymbolIndex.IsValid()
				? SharedSymbolIndex->FindProperty(Object->GetStableKey(), Name)
				: nullptr;
			if (SharedEntry && SharedEntry->Set == FrozenDefinitions)
			{
				SharedEntry = nullptr;
			}
			if (!SharedEntry && FrozenHostLayer.IsValid())
			{
				if (const auto* HostProperties = FrozenHostLayer->Properties.Find(Object->GetStableKey()))
				{
					SharedEntry = HostProperties->Find(Name);
				}
			}
			if (SharedEntry)
			{
				if (SharedSymbolIndex.IsValid())
				{
					RecordReferencedExternalDefinitionUnlocked(SharedEntry->Set);
				}
				asSDeclarationIdentityDescriptor Identity;
				Identity.StableScope = SharedEntry->StableScope;
				Identity.Owner = SharedEntry->OwnerKey;
				Identity.Kind = asEDeclarationIdentityKind::Property;
				Identity.Name = SharedEntry->PropName;
				asSExternalProperty View;
				if (Context.GetTypeContext()->GetIdentityRegistry().InternDeclaration(Identity, View.Key) == asETypeIdentityStatus::Succeeded)
				{
					View.OwnerKey = SharedEntry->OwnerKey;
					View.Property = SharedEntry->Property;
					return View;
				}
			}
		}
		return {};
	}

	asCRecordDecl* asCCompilationSession::FindRecordDeclaration(const asSStableKey& Identity) const
	{
		return RecordDeclarations.FindRef(Identity);
	}
	asCNamedDecl* asCCompilationSession::FindNominalDeclaration(const asSStableKey& Identity) const
	{
		return NominalDeclarations.FindRef(Identity);
	}

	asCQualType asCCompilationSession::ResolveStructuredType(const asSTypeSyntax& Syntax,
		const TFunction<asCType*(const FString&, bool)>& LookupType, int32 Depth, FString* OutReason)
	{
		auto Fail = [&](const TCHAR* Reason) -> asCQualType
		{
			if (OutReason && OutReason->IsEmpty()) *OutReason = Reason;
			return {};
		};
		if (Depth > 64 || !Syntax.IsValid()) return Fail(TEXT("unresolved-type"));
		asCType* Type = LookupType(Syntax.GetQualifiedName(), Syntax.bGlobal);
		if (!Type) return Fail(TEXT("unresolved-type"));
		auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
		TArray<asCQualType> Arguments;
		for (const auto& Argument : Syntax.GenericArguments)
		{
			auto Resolved = ResolveStructuredType(Argument, LookupType, Depth + 1, OutReason);
			if (!Resolved.IsValid()) return Fail(TEXT("unresolved-type"));
			if (const auto* Builtin = dyn_cast<asCBuiltinType>(Resolved.GetType()); Builtin && Builtin->GetPrimitive() == asEPrimitiveType::Void)
				return Fail(TEXT("invalid-qualifier"));
			Arguments.Add(Resolved);
		}
		auto Instantiate = [&](asCType* Template, TArray<asCQualType> ActualArguments) -> asCType*
		{
			const auto* Nominal = dyn_cast<asCNominalType>(Template);
			asSNominalTypeDescriptor Decl;
			if (!Nominal || Registry.ResolveNominalType(Nominal->GetDeclarationIdentity(), Decl) != asETypeIdentityStatus::Succeeded)
			{
				if (OutReason && OutReason->IsEmpty()) *OutReason = TEXT("unresolved-type");
				return nullptr;
			}
			if (Decl.GenericArity != asUINT(ActualArguments.Num()))
			{
				if (OutReason && OutReason->IsEmpty()) *OutReason = TEXT("generic-arity");
				return nullptr;
			}
			asSStableTypeUseDescriptor Use;
			Use.Kind = asETypeUseKind::Nominal; Use.Declaration = Nominal->GetDeclarationIdentity();
			for (const auto& Argument : ActualArguments)
			{
				asSStableKey Key;
				if (Argument.GetStableIdentity(Registry, Key) != asETypeIdentityStatus::Succeeded)
				{
					if (OutReason && OutReason->IsEmpty()) *OutReason = TEXT("unresolved-type");
					return nullptr;
				}
				Use.Arguments.Add(Key);
			}
			asSStableKey Key;
			if (Registry.InternTypeUse(Use, Key) != asETypeIdentityStatus::Succeeded)
			{
				if (OutReason && OutReason->IsEmpty()) *OutReason = TEXT("unresolved-type");
				return nullptr;
			}
			asCGenericType* Generic = Context.GetGenericType(Template, MoveTemp(ActualArguments), Key);
			if (!Generic || !EnsureNativeTemplateInstance(*Generic))
			{
				if (OutReason && OutReason->IsEmpty()) *OutReason = TEXT("native-template-instantiation-failed");
				return nullptr;
			}
			return Generic;
		};
		if (!Arguments.IsEmpty()) Type = Instantiate(Type, MoveTemp(Arguments));
		else if (const auto* Nominal = dyn_cast<asCNominalType>(Type))
		{
			asSNominalTypeDescriptor Decl;
			if (Registry.ResolveNominalType(Nominal->GetDeclarationIdentity(), Decl) != asETypeIdentityStatus::Succeeded)
				return Fail(TEXT("unresolved-type"));
			if (Decl.GenericArity) return Fail(TEXT("generic-arity"));
		}
		if (!Type) return {};
		for (const auto& Dimension : Syntax.ArrayDimensions)
		{
			if (!Dimension.IsOrdered()) return Fail(TEXT("unresolved-type"));
			asCQualType Element;
			asETypeQualifiers ElementQualifiers = asETypeQualifiers::None;
			if (const auto* Nominal = dyn_cast<asCNominalType>(Type))
				if ((GetInheritedReferenceFlags(Nominal->GetDeclarationIdentity()) & asOBJ_IMPLICIT_HANDLE) != 0)
					ElementQualifiers = asETypeQualifiers::Handle;
			if (!asCQualType::TryCreate(Type, ElementQualifiers, Element)) return Fail(TEXT("invalid-qualifier"));
			asCType* Template = LookupType(Context.GetTypeContext()->GetOptions().ArrayTemplateTypeName, false);
			Type = Instantiate(Template, {Element});
			if (!Type) return {};
		}
		asETypeQualifiers Qualifiers = asETypeQualifiers::None;
		if (Syntax.bConst) Qualifiers = Qualifiers | asETypeQualifiers::Const;
		bool bImplicitHandle = false;
		if (const auto* Nominal = dyn_cast<asCNominalType>(Type))
		{
			bImplicitHandle = (GetInheritedReferenceFlags(Nominal->GetDeclarationIdentity()) & asOBJ_IMPLICIT_HANDLE) != 0;
		}
		if (Syntax.bHandle || bImplicitHandle) Qualifiers = Qualifiers | asETypeQualifiers::Handle;
		if (Syntax.Reference != asETypeReferenceDirection::None) Qualifiers = Qualifiers | asETypeQualifiers::Reference;
		if (const auto* Builtin = dyn_cast<asCBuiltinType>(Type))
			if (Syntax.bHandle || (Builtin->GetPrimitive() == asEPrimitiveType::Void && Qualifiers != asETypeQualifiers::None))
				return Fail(TEXT("invalid-qualifier"));
		asCQualType Result;
		if (!asCQualType::TryCreate(Type, Qualifiers, Result)) return Fail(TEXT("invalid-qualifier"));
		return Result;
	}

	asCQualType asCCompilationSession::ResolveTypeSyntax(const asSTypeSyntax& Syntax, const asCDecl& Scope)
	{
		return ResolveStructuredType(Syntax, [&](const FString& Name, bool Global) -> asCType*
		{
			const auto& Options = Context.GetTypeContext()->GetOptions();
			asEPrimitiveType Primitive = asEPrimitiveType::Invalid;
			if (Name == TEXT("void")) Primitive = asEPrimitiveType::Void;
			else if (Name == TEXT("bool")) Primitive = asEPrimitiveType::Bool;
			else if (Name == TEXT("int8")) Primitive = asEPrimitiveType::Int8;
			else if (Name == TEXT("int16")) Primitive = asEPrimitiveType::Int16;
			else if (Name == TEXT("int") || Name == TEXT("int32")) Primitive = asEPrimitiveType::Int32;
			else if (Name == TEXT("int64")) Primitive = asEPrimitiveType::Int64;
			else if (Name == TEXT("uint8")) Primitive = asEPrimitiveType::UInt8;
			else if (Name == TEXT("uint16")) Primitive = asEPrimitiveType::UInt16;
			else if (Name == TEXT("uint") || Name == TEXT("uint32")) Primitive = asEPrimitiveType::UInt32;
			else if (Name == TEXT("uint64")) Primitive = asEPrimitiveType::UInt64;
			else if (Name == TEXT("float")) Primitive = Options.FloatIsFloat64 ? asEPrimitiveType::Float64 : asEPrimitiveType::Float32;
			else if (Name == TEXT("float32")) Primitive = asEPrimitiveType::Float32;
			else if (Name == TEXT("double") || Name == TEXT("float64")) Primitive = asEPrimitiveType::Float64;
			if (Primitive != asEPrimitiveType::Invalid) return Context.GetBuiltinType(Primitive);
			TArray<FString> TypeScope;
			if (!Global)
				for (const asCDeclContext* Parent = Scope.GetDeclContext(); Parent; )
				{
					const asCDecl* Owner = Parent->GetOwnerDecl();
					if (!Owner) break;
					if (const auto* Named = dyn_cast<asCNamedDecl>(Owner); Named &&
						(isa<asCNamespaceDecl>(Named) || isa<asCRecordDecl>(Named))) TypeScope.Insert(Named->GetName(), 0);
					Parent = Owner->GetDeclContext();
				}
			for (;;)
			{
				const FString Qualified = TypeScope.IsEmpty() ? Name : FString::Join(TypeScope, TEXT("::")) + TEXT("::") + Name;
				asCType* Result = nullptr;
				if (const auto* Found = QualifiedLookup.Find(Qualified))
					for (asCDecl* Decl : *Found)
						if (const auto* Named = dyn_cast<asCNamedDecl>(Decl))
							if (asCType* Declared = GetDeclaredType(Named->GetStableIdentity()))
							{
								if (Result && Result != Declared) return nullptr;
								Result = Declared;
							}
				if (Result) return Result;
				// A same-name namespace can contain the record's constructor.
				// Continue type lookup past that callable to the enclosing record.
				if (TypeScope.IsEmpty()) break;
				TypeScope.Pop();
			}
			// Search explicit environment entries with the same enclosing-scope
			// order as declarations; never scan an Engine or the global registry.
			if (!Global)
			{
				TArray<FString> Parts;
				for (auto* Parent = Scope.GetDeclContext(); Parent; )
				{
					auto* Owner = Parent->GetOwnerDecl();
					if (!Owner) break;
					if (const auto* Named = dyn_cast<asCNamedDecl>(Owner); Named &&
						(isa<asCNamespaceDecl>(Named) || isa<asCRecordDecl>(Named))) Parts.Insert(Named->GetName(), 0);
					Parent = Owner->GetDeclContext();
				}
				while (!Parts.IsEmpty())
				{
					if (auto* External = FindExternalType(FString::Join(Parts, TEXT("::")) + TEXT("::") + Name)) return External;
					Parts.Pop();
				}
			}
			return FindExternalType(Name);
		});
	}
END_AS_NAMESPACE
