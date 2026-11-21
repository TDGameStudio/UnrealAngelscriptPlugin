#include "Binds/Bind_TSubclassOf_Native.h"
#include "Binds/Bind_NativeReferenceDeclarations.h"
#include "Core/AngelscriptEngine.h"
#include "Binds/Bind_TSubclassOf.h"
#include "Binds/Bind_UObject.h"
#include "as_definitions.h"
#include "as_objecttype.h"
#include "as_namespace.h"
#include "as_scriptfunction.h"
#include "frontend/Sema/as_call_assessment.h"
#include "frontend/AST/as_type_context.h"
#include "frontend/AST/as_ast_context.h"

namespace UE::Angelscript::Private
{
namespace NativeSubclassBinding
{
	using FValue = TSubclassOf<UObject>;
	FValue& Self(asIScriptGeneric* Call) { return *static_cast<FValue*>(Call->GetObject()); }
	void Construct(asIScriptGeneric* Call) { new (Call->GetObject()) FValue(nullptr); }
	void CopyConstruct(asIScriptGeneric* Call) { new (Call->GetObject()) FValue(*static_cast<const FValue*>(Call->GetArgAddress(0))); }
	void Destruct(asIScriptGeneric* Call) { Self(Call).~FValue(); }
	void Assign(asIScriptGeneric* Call) { Self(Call) = *static_cast<const FValue*>(Call->GetArgAddress(0)); Call->SetReturnAddress(&Self(Call)); }
	void FromClass(asIScriptGeneric* Call)
	{
		FAngelscriptSubclassOfHelpers::ImplicitConstruct(static_cast<FValue*>(Call->GetObject()),
			static_cast<asCObjectType*>(Call->GetAuxiliary()), static_cast<UClass*>(Call->GetArgObject(0)));
	}
	void AssignClass(asIScriptGeneric* Call)
	{
		FAngelscriptSubclassOfHelpers::SetClass(&Self(Call),
			static_cast<asCObjectType*>(Call->GetAuxiliary()), static_cast<UClass*>(Call->GetArgObject(0)));
	}
	void Get(asIScriptGeneric* Call) { Call->SetReturnObject(Self(Call).Get()); }
	void GetDefaultObject(asIScriptGeneric* Call) { Call->SetReturnObject(Self(Call).GetDefaultObject()); }
	void AddReversedString(asIScriptGeneric* Call)
	{
		auto* Result = new (Call->GetAddressOfReturnLocation()) FString(*static_cast<const FString*>(Call->GetArgAddress(0)));
		FAngelscriptUObjectBinds::AppendToString(Self(Call).Get(), *Result);
	}
	void HashValue(asIScriptGeneric* Call) { Call->SetReturnDWord(GetTypeHash(Self(Call).Get())); }
	void IsValid(asIScriptGeneric* Call) { Call->SetReturnByte(Self(Call).Get() ? 1 : 0); }
	void IsChildOf(asIScriptGeneric* Call) { Call->SetReturnByte(FAngelscriptSubclassOfHelpers::IsChildOf(&Self(Call), static_cast<UClass*>(Call->GetArgObject(0))) ? 1 : 0); }
	void EqualsValue(asIScriptGeneric* Call) { Call->SetReturnByte(FAngelscriptSubclassOfHelpers::OpEquals(&Self(Call), *static_cast<FValue*>(Call->GetArgAddress(0))) ? 1 : 0); }
	void EqualsClass(asIScriptGeneric* Call) { Call->SetReturnByte(FAngelscriptSubclassOfHelpers::OpEqualsClass(&Self(Call), static_cast<UClass*>(Call->GetArgObject(0))) ? 1 : 0); }
	bool BindSubclassFunction(asCDefinitions& Definitions, asCObjectType& Owner, asCObjectType* Operations,
		const char* Name, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind Kind, const asCDataType& Return,
		TConstArrayView<asSDefinitionParameter> Parameters, bool bConst, asGENFUNC_t Callback, asEBehaviours Behaviour = asBEHAVE_MAX, bool bImplicit = false)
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
		if (bImplicit) Identity.DefinitionModifiers = asEFunctionDefinitionModifiers::ImplicitConstructor;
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
		Function->traits.SetTrait(asTRAIT_IMPLICITCONSTRUCTOR, bImplicit);
		if (bImplicit) Owner.hasImplicitConstructors = true;
		return Behaviour == asBEHAVE_MAX || Definitions.AddBehaviour(Owner, Behaviour, *Function) == asEDefinitionResult::Succeeded;
	}
}

bool BindNativeSubclassInstance(asCDefinitions& Definitions, asCObjectType& Instance)
{
	using namespace NativeSubclassBinding;
	if (Instance.templateSubTypes.GetLength() != 1 || !Instance.GetTemplateDefinition()) return false;
	asCObjectType* Subtype = CastToObjectType(Instance.templateSubTypes[0].GetTypeInfo());
	// Current-source classes acquire their UClass at publication. Their native
	// UObject ancestry is already available while definitions are built.
	if (!Subtype || !(Subtype->flags & asOBJ_REF)
		|| (!Subtype->GetUserData() && !IsUObjectReferenceType(Subtype))) return false;
	// Fresh specializations own a separate graph and retain the template's Host graph.
	asCTypeInfo* ClassType = Instance.GetTemplateDefinition()->GetDefinitions()->FindType("UClass");
	if (!ClassType) return false;
	asCDataType Class = asCDataType::CreateType(ClassType, false); Class.MakeHandle(true);
	asCDataType Value = asCDataType::CreateType(&Instance, false);
	asCDataType DefaultObject = asCDataType::CreateType(Subtype, false); DefaultObject.MakeHandle(true);
	asCDataType Reference = Value; Reference.MakeReference(true);
	asSDefinitionParameter Other; Other.Name = "Other"; Other.Type = Reference; Other.Type.MakeReadOnly(true); Other.Flags = asTM_INREF;
	asSDefinitionParameter Input; Input.Name = "Class"; Input.Type = Class;
	asSDefinitionParameter OtherClass = Input; OtherClass.Name = "Other";
	using EKind = AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind;
	const asCDataType Void = Definitions.Primitive(ttVoid);
	const bool bBound = BindSubclassFunction(Definitions, Instance, &Instance, Instance.GetName(), EKind::Constructor, Void, {}, false, &Construct, asBEHAVE_CONSTRUCT)
		&& BindSubclassFunction(Definitions, Instance, &Instance, Instance.GetName(), EKind::Constructor, Void, MakeArrayView(&Other, 1), false, &CopyConstruct, asBEHAVE_CONSTRUCT)
		&& BindSubclassFunction(Definitions, Instance, &Instance, "~TSubclassOf", EKind::Destructor, Void, {}, false, &Destruct, asBEHAVE_DESTRUCT)
		&& BindSubclassFunction(Definitions, Instance, &Instance, "opAssign", EKind::Method, Reference, MakeArrayView(&Other, 1), false, &Assign)
		&& BindSubclassFunction(Definitions, Instance, &Instance, "opAssign", EKind::Method, Void, MakeArrayView(&Input, 1), false, &AssignClass)
		&& BindSubclassFunction(Definitions, Instance, &Instance, Instance.GetName(), EKind::Constructor, Void, MakeArrayView(&Input, 1), false, &FromClass, asBEHAVE_CONSTRUCT, true)
		&& BindSubclassFunction(Definitions, Instance, &Instance, "Get", EKind::Method, Class, {}, true, &Get)
		&& BindSubclassFunction(Definitions, Instance, &Instance, "GetDefaultObject", EKind::Method, DefaultObject, {}, true, &GetDefaultObject)
		&& BindSubclassFunction(Definitions, Instance, &Instance, "opImplCast", EKind::Method, Class, {}, true, &Get)
		&& BindSubclassFunction(Definitions, Instance, &Instance, "opImplConv", EKind::Method, Class, {}, true, &Get)
		&& BindSubclassFunction(Definitions, Instance, &Instance, "GetHash", EKind::Method, Definitions.Primitive(ttUInt), {}, true, &HashValue)
		&& BindSubclassFunction(Definitions, Instance, &Instance, "IsValid", EKind::Method, Definitions.Primitive(ttBool), {}, true, &IsValid)
		&& BindSubclassFunction(Definitions, Instance, &Instance, "IsChildOf", EKind::Method, Definitions.Primitive(ttBool), MakeArrayView(&OtherClass, 1), true, &IsChildOf)
		&& BindSubclassFunction(Definitions, Instance, &Instance, "opEquals", EKind::Method, Definitions.Primitive(ttBool), MakeArrayView(&Other, 1), true, &EqualsValue)
		&& BindSubclassFunction(Definitions, Instance, &Instance, "opEquals", EKind::Method, Definitions.Primitive(ttBool), MakeArrayView(&OtherClass, 1), true, &EqualsClass);
	if (!bBound) return false;
	auto* StringInfo = Instance.GetTemplateDefinition()->GetDefinitions()->FindType("FString");
	if (!StringInfo) return true;
	asCDataType String = asCDataType::CreateType(StringInfo, false);
	asSDefinitionParameter Prefix; Prefix.Name = "Prefix"; Prefix.Type = String;
	Prefix.Type.MakeReference(true); Prefix.Type.MakeReadOnly(true); Prefix.Flags = asTM_INREF;
	return BindSubclassFunction(Definitions, Instance, &Instance, "opAdd_r", EKind::Method, String, MakeArrayView(&Prefix, 1), true, &AddReversedString);

}
}
