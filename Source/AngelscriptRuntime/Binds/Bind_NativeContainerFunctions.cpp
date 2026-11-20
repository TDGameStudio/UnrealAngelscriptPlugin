#include "Binds/Bind_NativeContainerFunctions.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "as_namespace.h"
#include "frontend/AST/as_type_context.h"

namespace UE::Angelscript::Private
{
	bool DescribeNativeContainerFunction(asCASTContext& Context, const asSStableKey& TemplateKey, const asSStableKey& OwnerKey,
		const char* Name, asEFunctionIdentityKind Kind, asCQualType Return, TArray<asCQualType> Parameters,
		TArray<FString> Names, TArray<asEParameterPassingMode> Modes, bool bConst, asSExternalCallable& Out,
		bool bImplicitConstructor)
	{
		auto& Registry = Context.GetTypeContext()->GetIdentityRegistry();
		asSNominalTypeDescriptor Template;
		if (Registry.ResolveNominalType(TemplateKey, Template) != asETypeIdentityStatus::Succeeded) return false;
		asSFunctionIdentityDescriptor Identity;
		Identity.StableScope = Template.StableScope; Identity.NamespacePath = Template.NamespacePath;
		Identity.Owner = OwnerKey; Identity.Kind = Kind; Identity.Name = UTF8_TO_TCHAR(Name);
		Identity.Modifiers = bConst ? asEFunctionIdentityModifiers::ConstMethod : asEFunctionIdentityModifiers::None;
		if (bImplicitConstructor) Identity.DefinitionModifiers = asEFunctionDefinitionModifiers::ImplicitConstructor;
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

	bool BindNativeContainerFunction(asCDefinitions& Definitions, asCObjectType& Owner, void* Operations,
		const char* Name, AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind Kind, const asCDataType& Return,
		TConstArrayView<asSDefinitionParameter> Parameters, bool bConst, asGENFUNC_t Callback, asEBehaviours Behaviour,
		bool bImplicitConstructor)
	{
		for (asCScriptFunction* Function : Definitions.GetFunctions())
		{
			if (Function->objectType != &Owner || (Kind != AS_NAMESPACE_QUALIFIER asEFunctionIdentityKind::Destructor && Function->name != Name) || Function->GetDeclarationKind() != Kind
				|| Function->GetParamCount() != static_cast<asUINT>(Parameters.Num()) || Function->IsReadOnly() != bConst || Function->returnType != Return) continue;
			bool bMatch = true;
			for (int32 Index = 0; Index < Parameters.Num(); ++Index)
				if (Function->parameterTypes[Index] != Parameters[Index].Type || Function->inOutFlags[Index] != Parameters[Index].Flags) bMatch = false;
			if (bMatch) return !bImplicitConstructor || Function->traits.GetTrait(asTRAIT_IMPLICITCONSTRUCTOR);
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
		if (!DescribeNativeContainerFunction(Types, Owner.GetTemplateDefinition()->GetStableKey(), Owner.GetStableKey(), Name, Kind,
			asCallAssessment::QualTypeFromHost(Types, Return), MoveTemp(ParameterTypes), MoveTemp(Names), MoveTemp(Modes), bConst, Declaration,
			bImplicitConstructor)) return false;
		const asSStableKey Key = Declaration.Key;
		asCScriptFunction* Function = nullptr;
		if (Definitions.CreateFunction(Key, Name, Owner.nameSpace ? Owner.nameSpace->name.AddressOf() : "", asFUNC_SYSTEM, Function) != asEDefinitionResult::Succeeded
			|| Definitions.DefineFunction(*Function, Return, Parameters, &Owner) != asEDefinitionResult::Succeeded
			|| Definitions.SetFunctionDeclarationFacts(*Function, Kind, &Owner) != asEDefinitionResult::Succeeded
			|| Definitions.BindNativeFunction(*Function, asFUNCTION(Callback), asCALL_GENERIC, nullptr, Operations) != asEDefinitionResult::Succeeded) return false;
		Function->SetReadOnly(bConst);
		if (bImplicitConstructor)
		{
			Function->traits.SetTrait(asTRAIT_IMPLICITCONSTRUCTOR, true);
			Owner.hasImplicitConstructors = true;
		}
		return Behaviour == asBEHAVE_MAX || Definitions.AddBehaviour(Owner, Behaviour, *Function) == asEDefinitionResult::Succeeded;
	}
}
