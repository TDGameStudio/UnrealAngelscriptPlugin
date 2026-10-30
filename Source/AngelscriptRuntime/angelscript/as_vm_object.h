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

ANGELSCRIPTRUNTIME_API void* asVmAllocateObject(asCObjectType* Type);
ANGELSCRIPTRUNTIME_API void asVmFreeObject(void* Payload);
ANGELSCRIPTRUNTIME_API asSVmObjectHeader* asVmHeaderFromPayload(void* Payload);
ANGELSCRIPTRUNTIME_API asCObjectType* asVmTypeFromPayload(void* Payload);
ANGELSCRIPTRUNTIME_API void asVmInvokeDestruct(void* Payload, asCObjectType* Type, asCScriptEngine* OwningEngine = nullptr);
// Internal runtime authority scoped to an owning destructor on this thread.
ANGELSCRIPTRUNTIME_API bool asVmHasCleanupAuthority(const asCScriptEngine* Engine);
ANGELSCRIPTRUNTIME_API int asVmAddRef(void* Payload);
ANGELSCRIPTRUNTIME_API int asVmRelease(void* Payload);
ANGELSCRIPTRUNTIME_API int asVmGetRefCount(void* Payload);
ANGELSCRIPTRUNTIME_API void asVmSetGcFlag(void* Payload, bool Flag);
ANGELSCRIPTRUNTIME_API bool asVmGetGcFlag(void* Payload);
ANGELSCRIPTRUNTIME_API bool asVmInvokeNativeBehaviour(void* Payload, asCObjectType* Type, asEBehaviours Behaviour, asCScriptEngine* Engine);
ANGELSCRIPTRUNTIME_API void asVmEnumValueReferences(void* Payload, asCObjectType* Type, asCScriptEngine* Engine);
ANGELSCRIPTRUNTIME_API void asVmReleaseValueReferences(void* Payload, asCObjectType* Type, asCScriptEngine* Engine);
ANGELSCRIPTRUNTIME_API void asVmEnumReferences(void* Payload, asCScriptEngine* Engine);
ANGELSCRIPTRUNTIME_API void asVmReleaseAllReferences(void* Payload, asCScriptEngine* Engine);
ANGELSCRIPTRUNTIME_API void asVmRecordConstructorCompletion(void* Payload, asCObjectType* Type);
ANGELSCRIPTRUNTIME_API void asVmAbortValueConstruction(void* Payload,asCObjectType* Type,asUINT ConstructedMemberCount,asCScriptEngine* Engine);
ANGELSCRIPTRUNTIME_API void asVmAbortPartialConstruction(void* Payload, asUINT ConstructedMemberCount);
ANGELSCRIPTRUNTIME_API asCLockableSharedBool* asVmGetWeakFlag(void* Payload);

END_AS_NAMESPACE
