#include "Binds/Bind_TArray_Native.h"
#include "Containers/ScriptArray.h"
#include "Misc/ScopeExit.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_namespace.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_vm_object.h"
#include "frontend/Sema/as_call_assessment.h"
#include "frontend/AST/as_type_context.h"
#include "frontend/AST/as_ast_context.h"
#include "frontend/AST/as_ast_cast.h"

namespace UE::Angelscript::Private
{
namespace NativeArrayBinding
{
	struct FNativeArrayOperations
	{
		asCDataType Element;
		asCObjectType* Object = nullptr;
		int32 Size = 0;
		uint32 Alignment = 1;
		bool bHandle = false;

		void* At(FScriptArray& Array, int32 Index) const { return static_cast<uint8*>(Array.GetData()) + SIZE_T(Index) * Size; }
		bool Failed(asCScriptEngine& Engine) const
		{
			asIScriptContext* Context = asGetActiveContext();
			return Context && Context->GetEngine() == &Engine && Context->GetState() == asEXECUTION_EXCEPTION;
		}
		bool Fail(asCScriptEngine& Engine, const char* Message) const
		{
			if (asIScriptContext* Context = asGetActiveContext(); Context && Context->GetEngine() == &Engine) Context->SetException(Message);
			return false;
		}
		asCScriptFunction* Constructor(asUINT Arity) const
		{
			if (!Object) return nullptr;
			for (asUINT Index = 0; Index < Object->metadataBehaviours.GetLength(); ++Index)
			{
				const auto& Behaviour = Object->metadataBehaviours[Index];
				if (Behaviour.kind == asBEHAVE_CONSTRUCT && Behaviour.function && Behaviour.function->funcType == asFUNC_SYSTEM
					&& Behaviour.function->GetParamCount() == Arity
					&& (!Arity || Behaviour.function->parameterTypes[0].GetTypeInfo() == Object)) return Behaviour.function;
			}
			return nullptr;
		}
		bool CopyElement(asCScriptEngine& Engine, void* Destination, void* Source) const
		{
			if (bHandle)
			{
				*static_cast<void**>(Destination) = *static_cast<void**>(Source);
				Engine.AddRefScriptObject(*static_cast<void**>(Destination), Object);
				return true;
			}
			if (!Object || (Object->flags & asOBJ_POD)) { FMemory::Memcpy(Destination, Source, Size); return true; }
			if (asCScriptFunction* Copy = Constructor(1))
			{
				if (auto Interface = Engine.AcquireSystemInterface(Copy))
				{
					Engine.CallObjectMethod(Destination, Source, Interface.get(), Copy);
					return !Failed(Engine);
				}
			}
			return Fail(Engine, "Array element has no native copy constructor.");
		}
		void DestroyElement(asCScriptEngine& Engine, void* Address) const
		{
			if (bHandle) Engine.ReleaseScriptObject(*static_cast<void**>(Address), Object);
			else if (Object) asVmInvokeDestruct(Address, Object, &Engine);
		}
		void DestroyElements(asCScriptEngine& Engine, FScriptArray& Array) const
		{
			for (int32 Index = Array.Num(); Index > 0; --Index) DestroyElement(Engine, At(Array, Index - 1));
		}
		bool Assign(asCScriptEngine& Engine, FScriptArray& Destination, FScriptArray& Source) const
		{
			if (&Destination == &Source) return true;
			FScriptArray Copy;
			int32 Constructed = 0;
			ON_SCOPE_EXIT { for (int32 Index = Constructed; Index > 0; --Index) DestroyElement(Engine, At(Copy, Index - 1)); };
			Copy.Add(Source.Num(), Size, Alignment);
			for (int32 Index = 0; Index < Source.Num(); ++Index)
			{
				if (!CopyElement(Engine, At(Copy, Index), At(Source, Index))) return false;
				++Constructed;
			}
			DestroyElements(Engine, Destination);
			Destination.MoveAssign(Copy, Size, Alignment);
			Constructed = 0;
			return true;
		}
		bool Add(asCScriptEngine& Engine, FScriptArray& Array, void* Source) const
		{
			// A source element can point into this array; preserve it before growth relocates storage.
			void* Preserved = nullptr;
			const UPTRINT Begin = reinterpret_cast<UPTRINT>(Array.GetData());
			const UPTRINT Address = reinterpret_cast<UPTRINT>(Source);
			if (Address >= Begin && Address < Begin + SIZE_T(Array.Num()) * Size)
			{
				Preserved = FMemory::Malloc(Size, Alignment);
				if (!Preserved || !CopyElement(Engine, Preserved, Source)) { FMemory::Free(Preserved); return false; }
				Source = Preserved;
			}
			ON_SCOPE_EXIT { if (Preserved) { DestroyElement(Engine, Preserved); FMemory::Free(Preserved); } };
			const int32 Index = Array.Add(1, Size, Alignment);
			if (CopyElement(Engine, At(Array, Index), Source)) return true;
			Array.Remove(Index, 1, Size, Alignment);
			return false;
		}
	};
	FNativeArrayOperations& Ops(asIScriptGeneric* Call) { return *static_cast<FNativeArrayOperations*>(Call->GetAuxiliary()); }
	asCScriptEngine& Engine(asIScriptGeneric* Call) { return *static_cast<asCScriptEngine*>(Call->GetEngine()); }
	FScriptArray& Self(asIScriptGeneric* Call) { return *static_cast<FScriptArray*>(Call->GetObject()); }
	void Construct(asIScriptGeneric* Call) { new (Call->GetObject()) FScriptArray(); }
	void CopyConstruct(asIScriptGeneric* Call)
	{
		new (Call->GetObject()) FScriptArray();
		if (!Ops(Call).Assign(Engine(Call), Self(Call), *static_cast<FScriptArray*>(Call->GetArgAddress(0)))) Self(Call).~FScriptArray();
	}
	void Destruct(asIScriptGeneric* Call) { Ops(Call).DestroyElements(Engine(Call), Self(Call)); Self(Call).~FScriptArray(); }
	void Assign(asIScriptGeneric* Call)
	{
		if (Ops(Call).Assign(Engine(Call), Self(Call), *static_cast<FScriptArray*>(Call->GetArgAddress(0)))) Call->SetReturnAddress(Call->GetObject());
	}
	void Add(asIScriptGeneric* Call) { Ops(Call).Add(Engine(Call), Self(Call), Call->GetArgAddress(0)); }
	void Empty(asIScriptGeneric* Call)
	{
		const int32 ReservedSize = static_cast<int32>(Call->GetArgDWord(0));
		if (ReservedSize < 0) { Ops(Call).Fail(Engine(Call), "Array reserve size cannot be negative."); return; }
		Ops(Call).DestroyElements(Engine(Call), Self(Call));
		Self(Call).Empty(ReservedSize, Ops(Call).Size, Ops(Call).Alignment);
	}
	void EnumReferences(asIScriptGeneric* Call)
	{
		for (int32 Index = 0; Index < Self(Call).Num(); ++Index)
		{
			void* Address = Ops(Call).At(Self(Call), Index);
			if (Ops(Call).bHandle)
			{
				void* Reference = *static_cast<void**>(Address);
				if (Reference && !(Ops(Call).Object->flags & asOBJ_NOCOUNT)) Engine(Call).GCEnumCallback(Reference);
			}
			else if (Ops(Call).Object && (Ops(Call).Object->flags & asOBJ_GC)) Engine(Call).ForwardGCEnumReferences(Address, Ops(Call).Object);
		}
	}
	void ReleaseReferences(asIScriptGeneric* Call)
	{
		Ops(Call).DestroyElements(Engine(Call), Self(Call));
		Self(Call).Empty(0, Ops(Call).Size, Ops(Call).Alignment);
	}
	void Num(asIScriptGeneric* Call) { Call->SetReturnDWord(Self(Call).Num()); }
	void Index(asIScriptGeneric* Call)
	{
		const int32 Offset = static_cast<int32>(Call->GetArgDWord(0));
		if (Offset < 0 || Offset >= Self(Call).Num()) { Ops(Call).Fail(Engine(Call), "Array index out of bounds."); return; }
		Call->SetReturnAddress(Ops(Call).At(Self(Call), Offset));
	}

	bool DescribeArrayFunction(asCASTContext& Context, const asSStableKey& TemplateKey, const asSStableKey& OwnerKey,
		const char* Name, asEFunctionIdentityKind Kind, asCQualType Return, TArray<asCQualType> Parameters,
		TArray<FString> Names, TArray<asEParameterPassingMode> Modes, bool bConst, asSExternalCallable& Out)
	{
		auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
		asSNominalTypeDescriptor Template;
		if (Registry.ResolveNominalType(TemplateKey, Template) != asETypeIdentityStatus::Succeeded) return false;
		asSFunctionIdentityDescriptor Identity;
		Identity.StableScope = Template.StableScope; Identity.NamespacePath = Template.NamespacePath;
		Identity.Owner = OwnerKey; Identity.Kind = Kind; Identity.Name = UTF8_TO_TCHAR(Name);
		Identity.Modifiers = bConst ? asEFunctionIdentityModifiers::ConstMethod : asEFunctionIdentityModifiers::None;
		if (!Return.IsValid() || Return.GetStableIdentity(Registry, Identity.ReturnType) != asETypeIdentityStatus::Succeeded
			|| Parameters.Num() != Modes.Num() || Parameters.Num() != Names.Num()) return false;
		for (int32 Index = 0; Index < Parameters.Num(); ++Index)
		{
			asSStableParameter Parameter; Parameter.PassingMode = Modes[Index];
			if (!Parameters[Index].IsValid() || Parameters[Index].GetStableIdentity(Registry, Parameter.Type) != asETypeIdentityStatus::Succeeded) return false;
			Identity.Parameters.Add(Parameter);
		}
		if (Registry.InternFunction(Identity, Out.Key) != asETypeIdentityStatus::Succeeded) return false;
		asSStableTypeUseDescriptor Signature;
		Signature.Kind = asETypeUseKind::Callable; Signature.ReturnType = Identity.ReturnType; Signature.Parameters = Identity.Parameters;
		asSStableKey SignatureKey;
		if (Registry.InternTypeUse(Signature, SignatureKey) != asETypeIdentityStatus::Succeeded) return false;
		Out.Signature = Context.GetFunctionType(Return, MoveTemp(Parameters), SignatureKey, MoveTemp(Modes));
		Out.ParameterNames = MoveTemp(Names); Out.OwnerKey = OwnerKey; Out.DeclarationKind = Kind; Out.bConstMethod = bConst;
		Out.QualifiedName = Template.Name + TEXT("::") + UTF8_TO_TCHAR(Name);
		return Out.Signature != nullptr;
	}

	bool BindArrayFunction(asCDefinitions& Definitions, asCObjectType& Owner, FNativeArrayOperations* Operations,
		const char* Name, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind Kind, const asCDataType& Return,
		TConstArrayView<asSDefinitionParameter> Parameters, bool bConst, asGENFUNC_t Callback, asEBehaviours Behaviour = asBEHAVE_MAX)
	{
		for (asCScriptFunction* Function : Definitions.GetFunctions())
		{
			if (Function->objectType != &Owner || (Kind != AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Destructor && Function->name != Name) || Function->GetDeclarationKind() != Kind
				|| Function->GetParamCount() != static_cast<asUINT>(Parameters.Num()) || Function->IsReadOnly() != bConst || Function->returnType != Return) continue;
			bool bMatch = true;
			for (int32 Index = 0; Index < Parameters.Num(); ++Index)
				if (Function->parameterTypes[Index] != Parameters[Index].Type || Function->inOutFlags[Index] != Parameters[Index].Flags) bMatch = false;
			if (bMatch) return true;
		}
		auto Context = Definitions.GetIdentityContext();
		if (!Context || !Owner.GetTemplateDefinition()) return false;
		auto MutableContext = ConstCastSharedPtr<AS_NAMESPACE_QUALIFIER asCTypeContext>(Context);
		auto& Registry = MutableContext->GetIdentityRegistry();
		AS_NAMESPACE_QUALIFIER asCASTContext Types{AS_NAMESPACE_QUALIFIER asCSourceManager(), MutableContext.ToSharedRef()};
		TArray<asCQualType> ParameterTypes; TArray<FString> Names; TArray<asEParameterPassingMode> Modes;
		for (const auto& Parameter : Parameters)
		{
			ParameterTypes.Add(asCallAssessment::QualTypeFromHost(Types, Parameter.Type)); Names.Add(UTF8_TO_TCHAR(Parameter.Name.AddressOf()));
			Modes.Add(Parameter.Flags == asTM_INREF ? asEParameterPassingMode::In
				: Parameter.Flags == asTM_OUTREF ? asEParameterPassingMode::Out
				: Parameter.Flags == asTM_INOUTREF ? asEParameterPassingMode::InOut : asEParameterPassingMode::Value);
		}
		asSExternalCallable Declaration;
		if (!DescribeArrayFunction(Types, Owner.GetTemplateDefinition()->GetStableKey(), Owner.GetStableKey(), Name, Kind,
			asCallAssessment::QualTypeFromHost(Types, Return), MoveTemp(ParameterTypes), MoveTemp(Names), MoveTemp(Modes), bConst, Declaration)) return false;
		const asSStableKey Key = Declaration.Key;
		asCScriptFunction* Function = nullptr;
		if (Definitions.CreateFunction(Key, Name, Owner.nameSpace ? Owner.nameSpace->name.AddressOf() : "", asFUNC_SYSTEM, Function) != asEDefinitionResult::Succeeded
			|| Definitions.DefineFunction(*Function, Return, Parameters, &Owner) != asEDefinitionResult::Succeeded
			|| Definitions.SetFunctionDeclarationFacts(*Function, Kind, &Owner) != asEDefinitionResult::Succeeded
			|| Definitions.BindNativeFunction(*Function, asFUNCTION(Callback), asCALL_GENERIC, nullptr, Operations) != asEDefinitionResult::Succeeded) return false;
		Function->SetReadOnly(bConst);
		return Behaviour == asBEHAVE_MAX || Definitions.AddBehaviour(Owner, Behaviour, *Function) == asEDefinitionResult::Succeeded;
	}
}

bool DescribeNativeArrayInstance(asCASTContext& Context, const asCGenericType& Generic, TArray<asSExternalCallable>& Out)
{
	using namespace NativeArrayBinding;
	const auto* Template = dyn_cast<asCNominalType>(Generic.GetTemplateType());
	if (!Template || Generic.GetArguments().Num() != 1) return false;
	const auto Qualify = [](asCQualType Type, asETypeQualifiers Flags)
	{
		asCQualType Result; asCQualType::TryCreate(Type.GetType(), Type.GetQualifiers() | Flags, Result); return Result;
	};
	asCQualType Array, Void, Int;
	asCQualType::TryCreate(const_cast<asCGenericType*>(&Generic), asETypeQualifiers::None, Array);
	asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Void), asETypeQualifiers::None, Void);
	asCQualType::TryCreate(Context.GetBuiltinType(asEPrimitiveType::Int32), asETypeQualifiers::None, Int);
	const auto Ref = asETypeQualifiers::Reference; const auto ConstRef = Ref | asETypeQualifiers::Const;
	const auto Element = Generic.GetArguments()[0];
	const auto AddDeclaration = [&](const char* Name, asEFunctionIdentityKind Kind, asCQualType Return,
		TArray<asCQualType> Parameters, TArray<FString> Names, TArray<asEParameterPassingMode> Modes, bool bConst = false, TArray<bool> Defaults = {})
	{
		asSExternalCallable Declaration;
		if (!DescribeArrayFunction(Context, Template->GetDeclarationIdentity(), Generic.GetStableIdentity(), Name, Kind,
			Return, MoveTemp(Parameters), MoveTemp(Names), MoveTemp(Modes), bConst, Declaration)) return false;
		Declaration.ParameterHasDefault = MoveTemp(Defaults);
		Out.Add(MoveTemp(Declaration)); return true;
	};
	using Kind = asEFunctionIdentityKind; using Mode = asEParameterPassingMode;
	return AddDeclaration("TArray", Kind::Constructor, Void, {}, {}, {})
		&& AddDeclaration("TArray", Kind::Constructor, Void, {Qualify(Array, ConstRef)}, {TEXT("Other")}, {Mode::In})
		&& AddDeclaration("~TArray", Kind::Destructor, Void, {}, {}, {})
		&& AddDeclaration("opAssign", Kind::Method, Qualify(Array, Ref), {Qualify(Array, ConstRef)}, {TEXT("Other")}, {Mode::In})
		&& AddDeclaration("Add", Kind::Method, Void, {Qualify(Element, ConstRef)}, {TEXT("Value")}, {Mode::In})
		&& AddDeclaration("Empty", Kind::Method, Void, {Int}, {TEXT("ReservedSize")}, {Mode::Value}, false, {true})
		&& AddDeclaration("Num", Kind::Method, Int, {}, {}, {}, true)
		&& AddDeclaration("opIndex", Kind::Method, Qualify(Element, Ref), {Int}, {TEXT("Index")}, {Mode::Value})
		&& AddDeclaration("opIndex", Kind::Method, Qualify(Element, ConstRef), {Int}, {TEXT("Index")}, {Mode::Value}, true);
}

bool BindNativeArrayInstance(asCDefinitions& Definitions, asCObjectType& Instance)
{
	using namespace NativeArrayBinding;
	if (Instance.templateSubTypes.GetLength() != 1 || !Instance.GetTemplateDefinition()) return false;
	auto Operations = MakeShared<FNativeArrayOperations, ESPMode::ThreadSafe>();
	Operations->Element = Instance.templateSubTypes[0];
	Operations->Object = CastToObjectType(Operations->Element.GetTypeInfo());
	Operations->bHandle = Operations->Element.IsObjectHandle() || (Operations->Object && (Operations->Object->flags & asOBJ_REF));
	asUINT NativeSize = 0, NativeAlignment = 0;
	if (Operations->Object && !Operations->bHandle && Operations->Object->GetDefinitions()->TryGetNativeLayout(*Operations->Object, NativeSize, NativeAlignment))
	{
		Operations->Size = static_cast<int32>(NativeSize);
		Operations->Alignment = NativeAlignment;
	}
	else
	{
		Operations->Size = Operations->bHandle ? sizeof(void*) : Operations->Element.GetSizeInMemoryBytes();
		Operations->Alignment = Operations->bHandle ? alignof(void*) : Operations->Object ? Operations->Object->alignment : FMath::Min(Operations->Size, 8);
	}
	if (Operations->Size <= 0 || Operations->Element.IsReference() || Operations->Element.IsReadOnly()
		|| (Operations->Element.GetTypeInfo() && !Operations->Object)
		|| (Operations->Object && !Operations->bHandle && !(Operations->Object->flags & asOBJ_POD) && !Operations->Constructor(1))) return false;
	if (Definitions.RetainNativeResource(Operations) != asEDefinitionResult::Succeeded) return false;
	asCDataType Array = asCDataType::CreateType(&Instance, false);
	asCDataType ArrayReference = Array; ArrayReference.MakeReference(true);
	asSDefinitionParameter Other; Other.Name = "Other"; Other.Type = ArrayReference; Other.Type.MakeReadOnly(true); Other.Flags = asTM_INREF;
	asSDefinitionParameter Value; Value.Name = "Value"; Value.Type = Operations->Element; Value.Type.MakeReadOnly(true); Value.Type.MakeReference(true); Value.Flags = asTM_INREF;
	asSDefinitionParameter Offset; Offset.Name = "Index"; Offset.Type = Definitions.Primitive(ttInt);
	asSDefinitionParameter Reserved; Reserved.Name = "ReservedSize"; Reserved.Type = Definitions.Primitive(ttInt); Reserved.DefaultArgument = "0";
	asCDataType ElementReference = Operations->Element; ElementReference.MakeReference(true);
	asCDataType ConstElementReference = ElementReference; ConstElementReference.MakeReadOnly(true);
	using EKind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind;
	const asCDataType Void = Definitions.Primitive(ttVoid);
	const bool ManagedReferences = Operations->Object && ((Operations->bHandle && !(Operations->Object->flags & asOBJ_NOCOUNT))
		|| (Operations->Object->flags & asOBJ_GC));
	if (ManagedReferences)
	{
		Instance.flags |= asOBJ_GC;
		if (!BindArrayFunction(Definitions, Instance, &Operations.Get(), "__gcEnumReferences", EKind::Behaviour, Void, {}, false, &EnumReferences, asBEHAVE_ENUMREFS)
			|| !BindArrayFunction(Definitions, Instance, &Operations.Get(), "__gcReleaseReferences", EKind::Behaviour, Void, {}, false, &ReleaseReferences, asBEHAVE_RELEASEREFS)) return false;
	}
	return BindArrayFunction(Definitions, Instance, &Operations.Get(), Instance.GetName(), EKind::Constructor, Void, {}, false, &Construct, asBEHAVE_CONSTRUCT)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), Instance.GetName(), EKind::Constructor, Void, MakeArrayView(&Other, 1), false, &CopyConstruct, asBEHAVE_CONSTRUCT)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), "~TArray", EKind::Destructor, Void, {}, false, &Destruct, asBEHAVE_DESTRUCT)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), "opAssign", EKind::Method, ArrayReference, MakeArrayView(&Other, 1), false, &Assign)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), "Add", EKind::Method, Void, MakeArrayView(&Value, 1), false, &Add)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), "Empty", EKind::Method, Void, MakeArrayView(&Reserved, 1), false, &Empty)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), "Num", EKind::Method, Definitions.Primitive(ttInt), {}, true, &Num)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), "opIndex", EKind::Method, ElementReference, MakeArrayView(&Offset, 1), false, &Index)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), "opIndex", EKind::Method, ConstElementReference, MakeArrayView(&Offset, 1), true, &Index);
}
}
