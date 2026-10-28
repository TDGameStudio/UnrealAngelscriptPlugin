/* Transient read-only views of frozen host callables. Metadata remains the owner. */
#pragma once

#include "as_definitions.h"
#include "frontend/Sema/as_type_identity.h"
#include <memory>

BEGIN_AS_NAMESPACE

class asCFunctionType;
class asCScriptFunction;
class asCObjectProperty;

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
		bool HasTypedDefaults = false;
	};

END_AS_NAMESPACE
