/*
   AngelCode Scripting Library
   Copyright (c) 2003-2017 Andreas Jonsson

   This software is provided 'as-is', without any express or implied
   warranty. In no event will the authors be held liable for any
   damages arising from the use of this software.

   Permission is granted to anyone to use this software for any
   purpose, including commercial applications, and to alter it and
   redistribute it freely, subject to the following restrictions:

   1. The origin of this software must not be misrepresented; you
      must not claim that you wrote the original software. If you use
      this software in a product, an acknowledgment in the product
      documentation would be appreciated but is not required.

   2. Altered source versions must be plainly marked as such, and
      must not be misrepresented as being the original software.

   3. This notice may not be removed or altered from any source
      distribution.

   The original version of this library can be located at:
   http://www.angelcode.com/angelscript/

   Andreas Jonsson
   andreas@angelcode.com
*/


//
// as_typeinfo.cpp
//


#include "as_typeinfo.h"
#include "as_definitions.h"
#include "as_config.h"
#include "as_scriptengine.h"

BEGIN_AS_NAMESPACE

asCTypeInfo::asCTypeInfo()
{
	externalRefCount.set(0);
	internalRefCount.set(1); // start with one internal ref-count
	engine = 0;
	module = 0;
	size = 0;
	flags = 0;
	typeId = -1; // start as -1 to signal that it hasn't been defined

	scriptSectionIdx = -1;
	declaredAt = 0;

	accessMask = 0xFFFFFFFF;
	nameSpace = 0;
}

asCTypeInfo::asCTypeInfo(asCScriptEngine *in_engine)
{
	externalRefCount.set(0);
	internalRefCount.set(1); // start with one internal ref count
	engine = in_engine;
	module = 0;
	size = 0;
	flags = 0;
	typeId = -1; // start as -1 to signal that it hasn't been defined
	typeInfoKind = asETypeInfoKind::LiveRegister;

	scriptSectionIdx = -1;
	declaredAt = 0;

	accessMask = 0xFFFFFFFF;
	nameSpace = engine->nameSpaces[0];
}

asCTypeInfo::asCTypeInfo(asCDefinitions& owner, const asSStableKey& key)
	: asCTypeInfo()
{
	definitions = &owner;
	stableKey = key;
	typeInfoKind = owner.GetOptions().Kind;
}

asCTypeInfo::~asCTypeInfo()
{
	if (definitions && definitions->DestroyCounters)
	{
		definitions->DestroyCounters->Types.fetch_add(1);
	}
}

asEFingerprintStatus asCTypeInfo::TryGetSchemaHash(asSSchemaHash& OutHash, TConstArrayView<uint8>* OutWitness) const
{
	OutHash = {};
	if (OutWitness)
	{
		*OutWitness = {};
	}
	if (!definitions)
	{
		return asEFingerprintStatus::InvalidDefinition;
	}
	return definitions->TryGetSchemaHash(*this, OutHash, OutWitness);
}

asEFingerprintStatus asCTypeInfo::TryGetLayoutHash(asSLayoutHash& OutHash, TConstArrayView<uint8>* OutWitness) const
{
	OutHash = {};
	if (OutWitness)
	{
		*OutWitness = {};
	}
	if (!definitions)
	{
		return asEFingerprintStatus::InvalidDefinition;
	}
	return definitions->TryGetLayoutHash(*this, OutHash, OutWitness);
}

// interface
int asCTypeInfo::AddRef() const
{
	if (definitions) definitions->RetainExternalReference();
	return externalRefCount.atomicInc();
}

// interface
int asCTypeInfo::Release() const
{
	if (definitions)
	{
		asCDefinitions* Owner = definitions;
		const int r = externalRefCount.atomicDec();
		Owner->ReleaseExternalReference();
		return r;
	}
	int r = externalRefCount.atomicDec();
	if (r == 0 && internalRefCount.get() == 0)
	{
		asDELETE(const_cast<asCTypeInfo*>(this), asCTypeInfo);
	}
	return r;
}

int asCTypeInfo::AddRefInternal()
{
	return internalRefCount.atomicInc();
}

int asCTypeInfo::ReleaseInternal()
{
	int r = internalRefCount.atomicDec();
	if (definitions) return r;

	if (r == 0)
	{
		// There are no more internal references, if there are also no
		// external references then it is time to delete the object type
		if (externalRefCount.get() == 0)
		{
			// If the engine is no longer set, then it has already been
			// released and we must take care of the deletion ourselves
			asDELETE(const_cast<asCTypeInfo*>(this), asCTypeInfo);
		}
	}

	return r;
}

// interface
void *asCTypeInfo::SetUserData(void *data, asPWORD type)
{
	if( type == 0 )
	{
		void *oldData = reinterpret_cast<void*>(plainUserData);
		plainUserData = reinterpret_cast<asPWORD>(data);
		return oldData;
	}

	if( engine )
	{
		ACQUIREEXCLUSIVE(engine->engineRWLock);
	}

	for( asUINT n = 0; n < userData.GetLength(); n += 2 )
	{
		if( userData[n] == type )
		{
			void *oldData = reinterpret_cast<void*>(userData[n + 1]);
			userData[n + 1] = reinterpret_cast<asPWORD>(data);

			if( engine )
			{
				RELEASEEXCLUSIVE(engine->engineRWLock);
			}

			return oldData;
		}
	}

	userData.PushLast(type);
	userData.PushLast(reinterpret_cast<asPWORD>(data));

	if( engine )
	{
		RELEASEEXCLUSIVE(engine->engineRWLock);
	}

	return 0;
}

void *asCTypeInfo::GetUserData(asPWORD type) const
{
	if( type == 0 )
		return reinterpret_cast<void*>(plainUserData);

	if( engine )
	{
		ACQUIRESHARED(engine->engineRWLock);
	}

	for( asUINT n = 0; n < userData.GetLength(); n += 2 )
	{
		if( userData[n] == type )
		{
			if( engine )
			{
				RELEASESHARED(engine->engineRWLock);
			}

			return reinterpret_cast<void*>(userData[n + 1]);
		}
	}

	if( engine )
	{
		RELEASESHARED(engine->engineRWLock);
	}

	return 0;
}

// interface
const char *asCTypeInfo::GetName() const
{
	return name.AddressOf();
}

// interface
const char *asCTypeInfo::GetNamespace() const
{
	if( nameSpace )
		return nameSpace->name.AddressOf();

	return 0;
}

// interface
//[UE++]: Widen returned type flags to preserve APV2 private high bits on the stock 2.38 layout.
asQWORD asCTypeInfo::GetFlags() const
{
	return flags;
}
//[UE--]

// interface
asUINT asCTypeInfo::GetSize() const
{
	return size;
}

// interface
int asCTypeInfo::GetTypeId() const
{
	if (definitions) return definitions->GetBoundTypeId(this);
	if (!engine) return -1;
	if (typeId == -1)
	{
		// We need a non const pointer to create the asCDataType object.
		// We're not breaking anything here because this function is not
		// modifying the object, so this const cast is safe.
		asCTypeInfo *ot = const_cast<asCTypeInfo*>(this);

		// The engine will define the typeId for this object type
		engine->GetTypeIdFromDataType(asCDataType::CreateType(ot, false));
	}

	return typeId;
}

// interface
asIScriptEngine *asCTypeInfo::GetEngine() const
{
	if (engine) return engine;
	if (definitions) return definitions->GetBoundEngine();
	return nullptr;
}

// interface
const char *asCTypeInfo::GetConfigGroup() const
{
	if (!engine) return nullptr;
	asCConfigGroup *group = engine->FindConfigGroupForTypeInfo(this);
	if (group == 0)
		return 0;

	return group->groupName.AddressOf();
}

// interface
asDWORD asCTypeInfo::GetAccessMask() const
{
	return accessMask;
}

// interface
int asCTypeInfo::GetProperty(asUINT index, const char **out_name, int *out_typeId, bool *out_isPrivate, bool *out_isProtected, int *out_offset, bool *out_isReference, asDWORD *out_accessMask, int *out_compositeOffset, bool *out_isCompositeIndirect) const
{
	UNUSED_VAR(index);
	if (out_name) *out_name = 0;
	if (out_typeId) *out_typeId = 0;
	if (out_isPrivate) *out_isPrivate = false;
	if (out_isProtected) *out_isProtected = false;
	if (out_offset) *out_offset = 0;
	if (out_isReference) *out_isReference = false;
	if (out_accessMask) *out_accessMask = 0;
	if (out_compositeOffset) *out_compositeOffset = 0;
	if (out_isCompositeIndirect) *out_isCompositeIndirect = false;
	return -1;
}

// internal
asCObjectType *CastToObjectType(asCTypeInfo *ti)
{
	// Allow call on null pointer
	if (ti == 0) return 0;

	// TODO: type: Should List pattern have its own type class?
	if ((ti->flags & (asOBJ_VALUE | asOBJ_REF | asOBJ_LIST_PATTERN)) && !(ti->flags & asOBJ_CALLABLE_TYPE))
		return static_cast<asCObjectType*>(ti);

	return 0;
}

// internal
asCEnumType *CastToEnumType(asCTypeInfo *ti)
{
	// Allow call on null pointer
	if (ti == 0) return 0;

	if (ti->flags & (asOBJ_ENUM))
		return static_cast<asCEnumType*>(ti);

	return 0;
}

// internal
asCTypedefType *CastToTypedefType(asCTypeInfo *ti)
{
	// Allow call on null pointer
	if (ti == 0) return 0;

	if (ti->flags & (asOBJ_TYPEDEF))
		return static_cast<asCTypedefType*>(ti);

	return 0;
}

// internal
asCCallableType *CastToCallableType(asCTypeInfo *ti)
{
	// Allow call on null pointer
	if (ti == 0) return 0;

	if (ti->flags & (asOBJ_CALLABLE_TYPE))
		return static_cast<asCCallableType*>(ti);

	return 0;
}

// internal
void asCTypeInfo::CleanUserData()
{
	if( engine == 0 )
	{
		plainUserData = 0;
		userData.SetLength(0);
		return;
	}

	asASSERT(engine);
	if( plainUserData )
	{
		for( asUINT c = 0; c < engine->cleanTypeInfoFuncs.GetLength(); c++ )
		{
			if( engine->cleanTypeInfoFuncs[c].type == 0 )
				engine->cleanTypeInfoFuncs[c].cleanFunc(this);
		}
	}
	plainUserData = 0;

	for( asUINT n = 0; n < userData.GetLength(); n += 2 )
	{
		if( userData[n + 1] )
		{
			for( asUINT c = 0; c < engine->cleanTypeInfoFuncs.GetLength(); c++ )
			{
				if( engine->cleanTypeInfoFuncs[c].type == userData[n] )
					engine->cleanTypeInfoFuncs[c].cleanFunc(this);
			}
		}
	}
	userData.SetLength(0);
}

// internal
////////////////////////////////////////////////////////////////////////////////////////

asCEnumType::~asCEnumType()
{
	asUINT n;
	for (n = 0; n < enumValues.GetLength(); n++)
	{
		if (enumValues[n])
			asDELETE(enumValues[n], asSEnumValue);
	}
	enumValues.SetLength(0);
}

// interface
asUINT asCEnumType::GetEnumValueCount() const
{
	return enumValues.GetLength();
}

// interface
const char *asCEnumType::GetEnumValueByIndex(asUINT index, int *outValue) const
{
	if (outValue)
		*outValue = 0;

	if (index >= enumValues.GetLength())
		return 0;

	if (outValue)
		*outValue = enumValues[index]->value;

	return enumValues[index]->name.AddressOf();
}

//////////////////////////////////////////////////////////////////////////////////////////

asCTypedefType::~asCTypedefType()
{
	DestroyInternal();
}

void asCTypedefType::DestroyInternal()
{
	if (definitions)
	{
		if (definitions->IsDestroying()) aliasForType = asCDataType();
		return;
	}
	if (engine == 0) return;

	// Release the object types held by the alias
	if (aliasForType.GetTypeInfo())
			aliasForType.GetTypeInfo()->ReleaseInternal();

	aliasForType = asCDataType::CreatePrimitive(ttVoid, false);

	CleanUserData();

	// Remove the type from the engine
	if (typeId != -1)
		engine->RemoveFromTypeIdMap(this);

	// Clear the engine pointer to mark the object type as invalid
	engine = 0;
}

// interface
int asCTypedefType::GetTypedefTypeId() const
{
	if (definitions) return definitions->GetBoundDataTypeId(aliasForType);
	if (!engine) return -1;
	return engine->GetTypeIdFromDataType(aliasForType);
}

//////////////////////////////////////////////////////////////////////////////////////////

asCCallableType::asCCallableType(asCScriptEngine *en, asCScriptFunction *func) : asCTypeInfo(en)
{
	asASSERT(func->funcType == asFUNC_CALLABLE_SIGNATURE);
	asASSERT(func->callableType == 0);

	// A function pointer is special kind of reference type
	flags       = asOBJ_REF | asOBJ_GC | asOBJ_CALLABLE_TYPE;
	name        = func->name;
	nameSpace   = func->nameSpace;
	module      = func->module;
	callableSignature     = func; // reference already counted by the asCScriptFunction constructor
	parentClass = 0;

	func->callableType = this;
}

asCCallableType::asCCallableType(asCDefinitions& owner,
	const asSStableKey& key, asCScriptFunction* func)
	: asCTypeInfo(owner, key), callableSignature(func), parentClass(nullptr)
{
	flags = asOBJ_REF | asOBJ_CALLABLE_TYPE;
}

asCCallableType::~asCCallableType()
{
	DestroyInternal();
}

void asCCallableType::DestroyInternal()
{
	if (definitions)
	{
		if (definitions->IsDestroying()) { callableSignature = nullptr; parentClass = nullptr; }
		return;
	}
	if (engine == 0) return;

	// Release the funcdef
	if( callableSignature )
		callableSignature->ReleaseInternal();
	callableSignature = 0;

	// Detach from parent class
	if (parentClass)
	{
		parentClass->childCallableTypes.RemoveValue(this);
		parentClass = 0;
	}

	CleanUserData();

	// Remove the type from the engine
	if (typeId != -1)
		engine->RemoveFromTypeIdMap(this);

	// Clear the engine pointer to mark the object type as invalid
	engine = 0;
}

// interface
asIScriptFunction *asCCallableType::GetCallableSignature() const
{
	return callableSignature;
}

// interface
asITypeInfo *asCCallableType::GetParentType() const
{
	return parentClass;
}

END_AS_NAMESPACE


