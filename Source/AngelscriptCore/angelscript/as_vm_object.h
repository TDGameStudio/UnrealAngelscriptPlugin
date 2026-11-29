/* Maintained Unreal AngelScript fork — SDK object header before payload. */
#pragma once

#include "as_config.h"
#include "as_atomic.h"
#include "angelscript.h"

BEGIN_AS_NAMESPACE

class asCObjectType;
class asCScriptEngine;
class asCLockableSharedBool;

struct asSVmObjectHeader
{
	static constexpr asUINT MagicValue = 0x564D4F42u;
	asUINT Magic = 0;
	asUINT PayloadSize = 0;
	asCAtomic RefCount;
	bool GcFlag = false;
	bool InGc = false;
	asCLockableSharedBool* WeakFlag = nullptr;
	asCObjectType* Type = nullptr;
	// Most-derived constructor that has returned successfully for this payload.
	asCObjectType* LastCompletedConstructorType = nullptr;
	asCScriptEngine* Engine = nullptr;
};

ANGELSCRIPTCORE_API void* asVmAllocateObject(asCObjectType* Type);
ANGELSCRIPTCORE_API void asVmFreeObject(void* Payload);
ANGELSCRIPTCORE_API asSVmObjectHeader* asVmHeaderFromPayload(void* Payload);
ANGELSCRIPTCORE_API asCObjectType* asVmTypeFromPayload(void* Payload);
ANGELSCRIPTCORE_API void asVmInvokeDestruct(void* Payload, asCObjectType* Type, asCScriptEngine* OwningEngine = nullptr);
// Internal runtime authority scoped to an owning destructor on this thread.
ANGELSCRIPTCORE_API bool asVmHasCleanupAuthority(const asCScriptEngine* Engine);
ANGELSCRIPTCORE_API int asVmAddRef(void* Payload);
ANGELSCRIPTCORE_API int asVmRelease(void* Payload);
ANGELSCRIPTCORE_API int asVmGetRefCount(void* Payload);
ANGELSCRIPTCORE_API void asVmSetGcFlag(void* Payload, bool Flag);
ANGELSCRIPTCORE_API bool asVmGetGcFlag(void* Payload);
ANGELSCRIPTCORE_API bool asVmInvokeNativeBehaviour(void* Payload, asCObjectType* Type, asEBehaviours Behaviour, asCScriptEngine* Engine);
ANGELSCRIPTCORE_API void asVmEnumValueReferences(void* Payload, asCObjectType* Type, asCScriptEngine* Engine);
ANGELSCRIPTCORE_API void asVmReleaseValueReferences(void* Payload, asCObjectType* Type, asCScriptEngine* Engine);
ANGELSCRIPTCORE_API void asVmEnumReferences(void* Payload, asCScriptEngine* Engine);
ANGELSCRIPTCORE_API void asVmReleaseAllReferences(void* Payload, asCScriptEngine* Engine);
ANGELSCRIPTCORE_API void asVmRecordConstructorCompletion(void* Payload, asCObjectType* Type);
ANGELSCRIPTCORE_API void asVmAbortValueConstruction(void* Payload,asCObjectType* Type,asUINT ConstructedMemberCount,asCScriptEngine* Engine);
ANGELSCRIPTCORE_API void asVmAbortPartialConstruction(void* Payload, asUINT ConstructedMemberCount);
ANGELSCRIPTCORE_API asCLockableSharedBool* asVmGetWeakFlag(void* Payload);

END_AS_NAMESPACE
