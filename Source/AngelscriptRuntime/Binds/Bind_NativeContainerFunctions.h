#pragma once
#include "as_definitions.h"
#include "frontend/AST/as_ast_context.h"
#include "frontend/Sema/as_call_assessment.h"

namespace UE::Angelscript::Private
{
    bool DescribeNativeContainerFunction(asCASTContext& Context, const asSStableKey& TemplateKey, const asSStableKey& OwnerKey,
        const char* Name, asEFunctionIdentityKind Kind, asCQualType Return, TArray<asCQualType> Parameters,
        TArray<FString> Names, TArray<asEParameterPassingMode> Modes, bool bConst, asSExternalCallable& Out,
        bool bImplicitConstructor = false);
    bool BindNativeContainerFunction(asCDefinitions& Definitions, asCObjectType& Owner, void* Operations,
        const char* Name, asEFunctionIdentityKind Kind, const asCDataType& Return,
        TConstArrayView<asSDefinitionParameter> Parameters, bool bConst, asGENFUNC_t Callback, asEBehaviours Behaviour = asBEHAVE_MAX,
        bool bImplicitConstructor = false);
}
