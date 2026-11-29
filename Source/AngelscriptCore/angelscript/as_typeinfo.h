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
// as_typeinfo.h
//



#ifndef AS_TYPEINFO_H
#define AS_TYPEINFO_H

#include "as_config.h"
#include "as_callable_storage.h"
#include "as_string.h"
#include "as_atomic.h"
#include "as_datatype.h"
#include "frontend/Basic/as_stable_key.h"
#include "as_metadata_fingerprint.h"
#include <memory>
#include <mutex>

BEGIN_AS_NAMESPACE

	enum class asETypeDeclKind : uint8;
	enum class asETypeInfoKind : asBYTE
	{
		HostProcess,
		ScriptEngine,
		LiveRegister
	};

class asCScriptEngine;
class asCDefinitions;
class asCDefinitions;
class asCModule;
class asCObjectType;
class asCEnumType;
class asCTypedefType;
class asCCallableType;
struct asSNameSpace;

// TODO: type: asCPrimitiveType shall be implemented to represent primitives (void, int, double, etc)

// TODO: type: asCTypeInfo should have an internal virtual method GetBehaviours. For asCObjectType it 
//             should return the beh member. For asCCallableType it should return the beh member of
//             engine->functionBehaviours. This will allow the code that needs the behaviour to handle 
//             both object types and funcdefs the same way

//[UE++]: Rename export macro to match the runtime module rename.
class ANGELSCRIPTCORE_API asCTypeInfo : public asITypeInfo
//[UE--]
{
public:
	//=====================================
	// From asITypeInfo
	//=====================================
	asIScriptEngine *GetEngine() const final;
	const char      *GetConfigGroup() const final;
	asDWORD          GetAccessMask() const final;

	// Memory management
	int AddRef() const;
	int Release() const;

	// Type info
	const char      *GetName() const final;
	const char      *GetNamespace() const final;
	asITypeInfo     *GetBaseType() const { return 0; }
	bool             DerivesFrom(const asITypeInfo *objType) const { UNUSED_VAR(objType); return 0; }
	bool             ShadowsFrom(const asITypeInfo *objType) const { UNUSED_VAR(objType); return 0; }
	//[UE++]: Widen object flags to preserve APV2 private high bits on the stock 2.38 layout.
	asQWORD          GetFlags() const final;
	//[UE--]
	asUINT           GetSize() const final;
	int              GetTypeId() const final;
	int              GetSubTypeId(asUINT subtypeIndex = 0) const { UNUSED_VAR(subtypeIndex); return -1; }
	asITypeInfo     *GetSubType(asUINT subtypeIndex = 0) const { UNUSED_VAR(subtypeIndex); return 0; }
	asUINT           GetSubTypeCount() const { return 0; }

	// Interfaces
	asUINT           GetInterfaceCount() const { return 0; }
	asITypeInfo     *GetInterface(asUINT index) const { UNUSED_VAR(index); return 0; }
	bool             Implements(const asITypeInfo *objType) const { UNUSED_VAR(objType); return false; }

	// Factories
	asUINT             GetFactoryCount() const { return 0; }
	asIScriptFunction *GetFactoryByIndex(asUINT index) const { UNUSED_VAR(index); return 0; }
	asIScriptFunction *GetFactoryByDecl(const char *decl) const { UNUSED_VAR(decl); return 0; }

	// Methods
	asUINT             GetMethodCount() const { return 0; }
	asIScriptFunction *GetMethodByIndex(asUINT index) const { UNUSED_VAR(index); return 0; }
	asIScriptFunction *GetMethodByName(const char *in_name) const { UNUSED_VAR(in_name); return 0; }
	asIScriptFunction *GetMethodByDecl(const char *decl) const { UNUSED_VAR(decl); return 0; }

	// Properties
	asUINT      GetPropertyCount() const { return 0; }
	int         GetProperty(asUINT index, const char **name, int *typeId, bool *isPrivate, bool *isProtected, int *offset, bool *isReference, asDWORD *accessMask, int *compositeOffset, bool *isCompositeIndirect) const;
	bool        IsPropertyInherited(asUINT index) const { return false; }
	const char *GetPropertyDeclaration(asUINT index, bool includeNamespace = false) const { UNUSED_VAR(index); UNUSED_VAR(includeNamespace); return 0; }

	// Behaviours
	asUINT             GetBehaviourCount() const { return 0; }
	asIScriptFunction *GetBehaviourByIndex(asUINT index, asEBehaviours *outBehaviour) const { UNUSED_VAR(index); UNUSED_VAR(outBehaviour); return 0; }

	// Child types
	asUINT       GetChildCallableTypeCount() const { return 0; }
	asITypeInfo *GetChildCallableType(asUINT index) const { UNUSED_VAR(index); return 0; }
	asITypeInfo *GetParentType() const { return 0; }

	// Enums
	virtual asUINT      GetEnumValueCount() const { return 0; }
	virtual const char *GetEnumValueByIndex(asUINT index, int *outValue) const { UNUSED_VAR(index); if (outValue) *outValue = 0; return 0; }

	// Typedef
	virtual int GetTypedefTypeId() const { return asERROR; }

	// Callable type
	virtual asIScriptFunction *GetCallableSignature() const { return 0; }

	// User data
	void *SetUserData(void *data, asPWORD type);
	void *GetUserData(asPWORD type = 0) const;

	//===========================================
	// Internal
	//===========================================
public:
	asCTypeInfo(asCScriptEngine *engine);
	virtual ~asCTypeInfo();
	const asSStableKey& GetStableKey() const { return stableKey; }
	asETypeInfoKind GetTypeInfoKind() const { return typeInfoKind; }
	asETypeDeclKind GetDeclarationKind() const { return static_cast<asETypeDeclKind>(declarationKind); }
	asUINT GetGenericArity() const { return genericArity; }
	asCDefinitions* GetDefinitions() const { return definitions; }
	asCTypeInfo* GetDeclarationOwner() const { return declarationOwner; }
	asEFingerprintStatus TryGetSchemaHash(asSSchemaHash& OutHash, TConstArrayView<uint8>* OutWitness = nullptr) const;
	asEFingerprintStatus TryGetLayoutHash(asSLayoutHash& OutHash, TConstArrayView<uint8>* OutWitness = nullptr) const;

	// Keep an internal reference counter to separate references coming from 
	// application or script objects and references coming from the script code
	virtual int AddRefInternal();
	virtual int ReleaseInternal();

	asDWORD GetInternalReferenceCountForTesting() const
	{
		return internalRefCount.get();
	}

	virtual void DestroyInternal() {}

	void CleanUserData();


	// These can be safely used on null pointers (which will return null)
	friend ANGELSCRIPTCORE_API asCObjectType  *CastToObjectType(asCTypeInfo *);
	friend ANGELSCRIPTCORE_API asCEnumType    *CastToEnumType(asCTypeInfo *);
	friend ANGELSCRIPTCORE_API asCTypedefType *CastToTypedefType(asCTypeInfo *);
	friend ANGELSCRIPTCORE_API asCCallableType *CastToCallableType(asCTypeInfo *);


	asCString                      name;
	asSNameSpace                *nameSpace;
	int                          size;
	int                          basePropertyOffset = 0;
	mutable int                  typeId;
	//[UE++]: Widen stored type flags to preserve APV2 private high bits on the stock 2.38 layout.
	asQWORD                      flags;
	//[UE--]
	asDWORD                      accessMask;

	// Store the script section where the code was declared
	int                             scriptSectionIdx;
	// Store the location where the function was declared (row in the lower 20 bits, and column in the upper 12)
	int                             declaredAt;

	asCScriptEngine  *engine;
	asCModule        *module;
	asPWORD           plainUserData = 0;
	asCArray<asPWORD> userData;

protected:
	friend class asCDefinitions;
	friend class asCScriptEngine;
	friend class asCConfigGroup;
	friend class asCModule;
	friend class asCObjectType;
	asCTypeInfo();
	asCTypeInfo(asCDefinitions& owner, const asSStableKey& key);

	mutable asCAtomic externalRefCount;
	asCAtomic         internalRefCount;
	asCDefinitions* definitions = nullptr;
	asETypeInfoKind typeInfoKind = asETypeInfoKind::ScriptEngine;
	asSStableKey stableKey;
	asBYTE declarationKind = 0;
	asUINT genericArity = 0;
	asCTypeInfo* declarationOwner = nullptr;
	mutable std::mutex metadataReferenceMutex;

};

struct asSEnumValue
{
	asCString name;
	int       value;
};

//[UE++]: Export enum-type internals for the AngelscriptTest module without changing layout.
class ANGELSCRIPTCORE_API asCEnumType : public asCTypeInfo
//[UE--]
{
public:
	asCEnumType(asCScriptEngine *engine) : asCTypeInfo(engine)
	{
	}
	~asCEnumType();

	asCArray<asSEnumValue*> enumValues;

	asUINT      GetEnumValueCount() const;
	const char *GetEnumValueByIndex(asUINT index, int *outValue) const;

protected:
	friend class asCDefinitions;
	asCEnumType(asCDefinitions& owner, const asSStableKey& key) : asCTypeInfo(owner, key) {}
	asCEnumType() : asCTypeInfo() {}
};

//[UE++]: Export typedef-type internals for the AngelscriptTest module without changing layout.
class ANGELSCRIPTCORE_API asCTypedefType : public asCTypeInfo
//[UE--]
{
public:
	asCTypedefType(asCScriptEngine *engine) : asCTypeInfo(engine) {}
	~asCTypedefType();

	void DestroyInternal();

	asCDataType aliasForType; // increase refCount for typeinfo inside datatype

	int GetTypedefTypeId() const;

protected:
	friend class asCDefinitions;
	asCTypedefType(asCDefinitions& owner, const asSStableKey& key) : asCTypeInfo(owner, key) {}
	asCTypedefType() : asCTypeInfo() {}
};

//[UE++]: Export callable-type internals for the AngelscriptTest module without changing layout.
class ANGELSCRIPTCORE_API asCCallableType : public asCTypeInfo
//[UE--]
{
public:
	asCCallableType(asCScriptEngine *engine, asCScriptFunction *func);
	~asCCallableType();

	asIScriptFunction *GetCallableSignature() const;
	asECallableStorage GetStorageKind() const { return nativeStorage; }
	asUINT GetNativeStorageSize() const { return nativeSize; }
	asUINT GetNativeStorageAlignment() const { return nativeAlignment; }
	asITypeInfo       *GetParentType() const;

	void DestroyInternal();
	asCScriptFunction *callableSignature;     // increases refCount
	// Authored value borrows belong to this nominal callable, since distinct
	// declarations may share one structural VM signature.
	asCArray<bool> sourceValueParameterBorrows;
	asCObjectType     *parentClass; // doesn't increase refCount

protected:
	friend class asCDefinitions;
	asECallableStorage nativeStorage = asECallableStorage::Compact;
	asUINT nativeSize = 0, nativeAlignment = 0;
	asCCallableType(asCDefinitions& owner, const asSStableKey& key, asCScriptFunction* func);
	asCCallableType() : asCTypeInfo(), callableSignature(0), parentClass(0) {}
};

ANGELSCRIPTCORE_API asCObjectType  *CastToObjectType(asCTypeInfo *);
ANGELSCRIPTCORE_API asCEnumType    *CastToEnumType(asCTypeInfo *);
ANGELSCRIPTCORE_API asCTypedefType *CastToTypedefType(asCTypeInfo *);
ANGELSCRIPTCORE_API asCCallableType *CastToCallableType(asCTypeInfo *);

END_AS_NAMESPACE

#endif
