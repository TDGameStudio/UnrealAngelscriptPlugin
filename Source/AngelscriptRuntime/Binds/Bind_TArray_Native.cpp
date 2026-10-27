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
	void Num(asIScriptGeneric* Call) { Call->SetReturnDWord(Self(Call).Num()); }
	void Index(asIScriptGeneric* Call)
	{
		const int32 Offset = static_cast<int32>(Call->GetArgDWord(0));
		if (Offset < 0 || Offset >= Self(Call).Num()) { Ops(Call).Fail(Engine(Call), "Array index out of bounds."); return; }
		Call->SetReturnAddress(Ops(Call).At(Self(Call), Offset));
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
		AS_NAMESPACE_QUALIFIER asSNominalTypeDescriptor Template;
		if (Registry.ResolveNominalType(Owner.GetTemplateDefinition()->GetStableKey(), Template) != AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded) return false;
		AS_NAMESPACE_QUALIFIER asCASTContext Types{AS_NAMESPACE_QUALIFIER asCSourceManager(), MutableContext.ToSharedRef()};
		AS_NAMESPACE_QUALIFIER asSFunctionIdentityDescriptor Identity;
		Identity.StableScope = Template.StableScope; Identity.NamespacePath = Template.NamespacePath;
		Identity.Owner = Owner.GetStableKey(); Identity.Kind = Kind; Identity.Name = UTF8_TO_TCHAR(Name);
		Identity.Modifiers = bConst ? AS_NAMESPACE_QUALIFIER asEFunctionIdentityModifiers::ConstMethod : AS_NAMESPACE_QUALIFIER asEFunctionIdentityModifiers::None;
		const auto ReturnType = AS_NAMESPACE_QUALIFIER asCallAssessment::QualTypeFromHost(Types, Return);
		if (!ReturnType.IsValid() || ReturnType.GetStableIdentity(Registry, Identity.ReturnType) != AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded) return false;
		for (const auto& Parameter : Parameters)
		{
			AS_NAMESPACE_QUALIFIER asSStableParameter Formal;
			const auto Type = AS_NAMESPACE_QUALIFIER asCallAssessment::QualTypeFromHost(Types, Parameter.Type);
			if (!Type.IsValid() || Type.GetStableIdentity(Registry, Formal.Type) != AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded) return false;
			Formal.PassingMode = Parameter.Flags == asTM_INREF ? AS_NAMESPACE_QUALIFIER asEParameterPassingMode::In
				: Parameter.Flags == asTM_INOUTREF ? AS_NAMESPACE_QUALIFIER asEParameterPassingMode::InOut : AS_NAMESPACE_QUALIFIER asEParameterPassingMode::Value;
			Identity.Parameters.Add(Formal);
		}
		AS_NAMESPACE_QUALIFIER asSStableKey Key;
		if (Registry.InternFunction(Identity, Key) != AS_NAMESPACE_QUALIFIER asETypeIdentityStatus::Succeeded) return false;
		asCScriptFunction* Function = nullptr;
		if (Definitions.CreateFunction(Key, Name, Owner.nameSpace ? Owner.nameSpace->name.AddressOf() : "", asFUNC_SYSTEM, Function) != asEDefinitionResult::Succeeded
			|| Definitions.DefineFunction(*Function, Return, Parameters, &Owner) != asEDefinitionResult::Succeeded
			|| Definitions.SetFunctionDeclarationFacts(*Function, Kind, &Owner) != asEDefinitionResult::Succeeded
			|| Definitions.BindNativeFunction(*Function, asFUNCTION(Callback), asCALL_GENERIC, nullptr, Operations) != asEDefinitionResult::Succeeded) return false;
		Function->SetReadOnly(bConst);
		return Behaviour == asBEHAVE_MAX || Definitions.AddBehaviour(Owner, Behaviour, *Function) == asEDefinitionResult::Succeeded;
	}
}

bool BindNativeArrayInstance(asCDefinitions& Definitions, asCObjectType& Instance)
{
	using namespace NativeArrayBinding;
	if (Instance.templateSubTypes.GetLength() != 1 || !Instance.GetTemplateDefinition()) return false;
	auto Operations = MakeShared<FNativeArrayOperations, ESPMode::ThreadSafe>();
	Operations->Element = Instance.templateSubTypes[0];
	Operations->Object = CastToObjectType(Operations->Element.GetTypeInfo());
	Operations->bHandle = Operations->Element.IsObjectHandle() || (Operations->Object && (Operations->Object->flags & asOBJ_REF));
	Operations->Size = Operations->bHandle ? sizeof(void*) : Operations->Element.GetSizeInMemoryBytes();
	Operations->Alignment = Operations->bHandle ? alignof(void*) : Operations->Object ? Operations->Object->alignment : FMath::Min(Operations->Size, 8);
	if (Operations->Size <= 0 || Operations->Element.IsReference() || Operations->Element.IsReadOnly()
		|| (Operations->Element.GetTypeInfo() && !Operations->Object)
		|| (Operations->Object && !Operations->bHandle && !(Operations->Object->flags & asOBJ_POD) && !Operations->Constructor(1))) return false;
	if (Definitions.RetainNativeResource(Operations) != asEDefinitionResult::Succeeded) return false;
	asCDataType Array = asCDataType::CreateType(&Instance, false);
	asCDataType ArrayReference = Array; ArrayReference.MakeReference(true);
	asSDefinitionParameter Other; Other.Name = "Other"; Other.Type = ArrayReference; Other.Type.MakeReadOnly(true); Other.Flags = asTM_INREF;
	asSDefinitionParameter Value; Value.Name = "Value"; Value.Type = Operations->Element; Value.Type.MakeReadOnly(true); Value.Type.MakeReference(true); Value.Flags = asTM_INREF;
	asSDefinitionParameter Offset; Offset.Name = "Index"; Offset.Type = Definitions.Primitive(ttInt);
	asCDataType ElementReference = Operations->Element; ElementReference.MakeReference(true);
	asCDataType ConstElementReference = ElementReference; ConstElementReference.MakeReadOnly(true);
	using EKind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind;
	const asCDataType Void = Definitions.Primitive(ttVoid);
	return BindArrayFunction(Definitions, Instance, &Operations.Get(), Instance.GetName(), EKind::Constructor, Void, {}, false, &Construct, asBEHAVE_CONSTRUCT)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), Instance.GetName(), EKind::Constructor, Void, MakeArrayView(&Other, 1), false, &CopyConstruct, asBEHAVE_CONSTRUCT)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), "~TArray", EKind::Destructor, Void, {}, false, &Destruct, asBEHAVE_DESTRUCT)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), "opAssign", EKind::Method, ArrayReference, MakeArrayView(&Other, 1), false, &Assign)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), "Add", EKind::Method, Void, MakeArrayView(&Value, 1), false, &Add)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), "Num", EKind::Method, Definitions.Primitive(ttInt), {}, true, &Num)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), "opIndex", EKind::Method, ElementReference, MakeArrayView(&Offset, 1), false, &Index)
		&& BindArrayFunction(Definitions, Instance, &Operations.Get(), "opIndex", EKind::Method, ConstElementReference, MakeArrayView(&Offset, 1), true, &Index);
}
}
