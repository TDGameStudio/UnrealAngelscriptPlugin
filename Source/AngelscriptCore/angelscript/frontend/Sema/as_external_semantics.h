/* Read-only native callable views; template declarations can precede final metadata. */
#pragma once

#include "as_definitions.h"
#include "frontend/Sema/as_type_identity.h"
#include <memory>
#include "Templates/Function.h"

BEGIN_AS_NAMESPACE

class asCFunctionType;
class asCScriptFunction;
class asCObjectProperty;

enum class asEReferenceTypeRelation : uint8 { Unrelated, Same, Upcast, Downcast, CommonBase };
using asFReferenceTypeRelationLookup = TFunction<asEReferenceTypeRelation(const asSStableKey&, const asSStableKey&)>;

struct asSExternalProperty
{
	asSStableKey Key;
	asSStableKey OwnerKey;
	const asCObjectProperty* Property = nullptr;
};

struct asSExternalGlobal
{
	const asCGlobalProperty* Property = nullptr;
	bool bAmbiguous = false;
	const asCEnumType* Enum = nullptr;
	asUINT EnumIndex = 0;
	asSStableKey EnumIdentity;
};

struct asSExternalCallable
	{
		asSStableKey Key;
		asCFunctionType* Signature = nullptr;
		asCScriptFunction* Function = nullptr;
		asSStableKey OwnerKey;
		asCDefinitions* Set = nullptr;
		FString QualifiedName;
		bool bConstMethod = false;
		TArray<FString> ParameterNames;
		asEFunctionIdentityKind DeclarationKind = asEFunctionIdentityKind::Invalid;
		// Availability only: the frozen function owns the actual default expression.
		TArray<bool> ParameterHasDefault;
	};

END_AS_NAMESPACE
