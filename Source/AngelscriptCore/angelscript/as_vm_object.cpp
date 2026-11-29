#include "as_vm_object.h"
#include "as_value_operations.h"
#include "as_objecttype.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "as_scriptobject.h"
#include "as_context.h"
#include "as_property.h"
#include "HAL/CriticalSection.h"
#include "HAL/UnrealMemory.h"

BEGIN_AS_NAMESPACE

namespace
{
	FCriticalSection GVmPayloadMutex;
	TMap<void*, asSVmObjectHeader*> GVmPayloadHeaders;
	thread_local const asCScriptEngine* GVmCleanupEngine = nullptr;

	void* AlignPointer(void* Pointer, asUINT Alignment)
	{
		const asPWORD Value = reinterpret_cast<asPWORD>(Pointer);
		const asPWORD Mask = static_cast<asPWORD>(Alignment) - 1;
		const asPWORD Aligned = (Value + Mask) & ~Mask;
		return reinterpret_cast<void*>(Aligned);
	}

	void RegisterPayload(void* Payload, asSVmObjectHeader* Header)
	{
		FScopeLock Lock(&GVmPayloadMutex);
		GVmPayloadHeaders.Add(Payload, Header);
	}

	void UnregisterPayload(void* Payload)
	{
		FScopeLock Lock(&GVmPayloadMutex);
		GVmPayloadHeaders.Remove(Payload);
	}
}

bool asVmHasCleanupAuthority(const asCScriptEngine* Engine)
{
	return Engine && Engine == GVmCleanupEngine;
}

void* asVmAllocateObject(asCObjectType* Type)
{
	if (!Type) return nullptr;
	if (Type->GetDefinitions() && Type->GetDefinitions()->GetState() == asEDefinitionState::Retired) return nullptr;
	asCScriptEngine* Engine = static_cast<asCScriptEngine*>(Type->GetEngine());
	if (Engine && !Engine->AcquireVmObjectLease()) return nullptr;
	Type->AddRef();
	const asUINT PayloadSize = Type->size > 0 ? static_cast<asUINT>(Type->size) : 4u;
	asUINT Align = static_cast<asUINT>(FMath::Max(8, Type->alignment));
	if (Align < static_cast<asUINT>(sizeof(void*))) Align = static_cast<asUINT>(sizeof(void*));
	const asUINT Prefix = sizeof(asSVmObjectHeader) + sizeof(void*);
	void* Base = FMemory::Malloc(Prefix + PayloadSize + Align, Align);
	if (!Base) { Type->Release(); if (Engine) Engine->ReleaseVmObjectLease(); return nullptr; }
	asSVmObjectHeader* Header = static_cast<asSVmObjectHeader*>(Base);
	Header->Magic = asSVmObjectHeader::MagicValue;
	Header->PayloadSize = PayloadSize;
	Header->RefCount.set(1);
	Header->GcFlag = false;
	Header->InGc = false;
	Header->WeakFlag = nullptr;
	Header->Type = Type;
	Header->LastCompletedConstructorType = nullptr;
	Header->Engine = Engine;
	char* Payload = static_cast<char*>(AlignPointer(static_cast<char*>(Base) + Prefix, Align));
	void** BackPointer = reinterpret_cast<void**>(Payload - sizeof(void*));
	*BackPointer = Base;
	FMemory::Memzero(Payload, PayloadSize);
	RegisterPayload(Payload, Header);
	if ((Type->flags & asOBJ_GC) && Type->GetEngine())
	{
		static_cast<asCScriptEngine*>(Type->GetEngine())->NotifyGarbageCollectorOfNewObject(Payload, Type);
		if (asSVmObjectHeader* Published = asVmHeaderFromPayload(Payload))
		{
			Published->InGc = true;
		}
	}
	return Payload;
}

void asVmFreeObject(void* Payload)
{
	asSVmObjectHeader* Header = asVmHeaderFromPayload(Payload);
	if (!Header) return;
	asCObjectType* Type = Header->Type;
	asCScriptEngine* Engine = Header->Engine;
	UnregisterPayload(Payload);
	FMemory::Free(Header);
	Type->Release();
	if (Engine) Engine->ReleaseVmObjectLease();
}

asSVmObjectHeader* asVmHeaderFromPayload(void* Payload)
{
	if (!Payload) return nullptr;
	FScopeLock Lock(&GVmPayloadMutex);
	if (asSVmObjectHeader* const* Found = GVmPayloadHeaders.Find(Payload)) return *Found;
	return nullptr;
}

asCObjectType* asVmTypeFromPayload(void* Payload)
{
	asSVmObjectHeader* Header = asVmHeaderFromPayload(Payload);
	return Header ? Header->Type : nullptr;
}

void asVmInvokeDestruct(void* Payload, asCObjectType* Type, asCScriptEngine* OwningEngine)
{
	if (!Payload || !Type) return;
	asCScriptEngine* Engine = OwningEngine ? OwningEngine : static_cast<asCScriptEngine*>(Type->GetEngine());
    const bool TaggedValue=(Type->flags&asOBJ_VALUE)&&Type->GetDefinitions()&&Type->GetDefinitions()->HasValueTypeTag(*Type);
    if(TaggedValue&&asValueTypeFromTag(Payload)) Engine=static_cast<asSValueTypeTag*>(Payload)->Engine;
	if (!Engine)
	{
		if (asSVmObjectHeader* Header = asVmHeaderFromPayload(Payload))
		{
			Engine = Header->Engine;
		}
	}
	if (!Engine || !Engine->BeginVmOperation(true)) return;
	struct FEndCleanup
	{
		asCScriptEngine* Engine;
		const asCScriptEngine* Previous;
		~FEndCleanup()
		{
			GVmCleanupEngine = Previous;
			Engine->EndVmOperation();
		}
	} Cleanup{Engine, GVmCleanupEngine};
	GVmCleanupEngine = Engine;
	bool bMetadataDestructor = false;
	for (asUINT Index = 0; Index < Type->metadataBehaviours.GetLength(); ++Index)
	{
		const asCObjectType::asSMetadataBehaviour& Behaviour = Type->metadataBehaviours[Index];
		if (Behaviour.kind != asBEHAVE_DESTRUCT || !Behaviour.function) continue;
		bMetadataDestructor = true;
		asCScriptFunction* Function = Behaviour.function;
		if (Function->funcType == asFUNC_SYSTEM)
		{
			if (auto Interface = Engine->AcquireSystemInterface(Function))
			{
				Engine->CallObjectMethod(Payload, Interface.get(), Function);
			}
			continue;
		}
		if (Function->funcType != asFUNC_SCRIPT) continue;
		asIScriptContext* Context = Engine->CreateContext();
		if (!Context) continue;
		if (static_cast<asCContext*>(Context)->PrepareForVmCleanup(Function) >= 0)
		{
			Context->SetObject(Payload);
			Context->Execute();
		}

		Context->Release();
	}
	if (!bMetadataDestructor && !(Type->flags & asOBJ_SCRIPT_OBJECT) && Type->beh.destruct)
		Engine->CallObjectMethod(Payload, Type->beh.destruct);
	if (Type->flags & asOBJ_SCRIPT_OBJECT)
	{
		// Non-handle reference members own their allocated values. Release local
		// members in reverse declaration order before invoking the base destructor.
		for (asUINT Index = Type->localProperties.GetLength(); Index > 0; --Index)
		{
			asCObjectProperty* Property = Type->localProperties[Index - 1];
			if (!Property || Property->type.IsReference()) continue;
            if(auto* Callable=CastToCallableType(Property->type.GetTypeInfo()))
            {
                if(Callable->GetStorageKind()==asECallableStorage::Compact)
                {
                    auto*& Function=*reinterpret_cast<asCScriptFunction**>(static_cast<char*>(Payload)+Property->byteOffset);
                    auto* Held=Function; Function=nullptr;
                    if(Held) Held->Release();
                }
                continue;
            }
			if (Property->type.IsObjectHandle())
			{
				void*& Held = *reinterpret_cast<void**>(static_cast<char*>(Payload) + Property->byteOffset);
				void* Object = Held; Held = nullptr;
				if (Object) Engine->ReleaseScriptObject(Object, Property->type.GetTypeInfo());
				continue;
			}

			asCObjectType* MemberType = CastToObjectType(Property->type.GetTypeInfo());
			if (!MemberType) continue;
			char* Address = static_cast<char*>(Payload) + Property->byteOffset;
			if (MemberType->flags & asOBJ_REF)
			{
				void* Owned = *reinterpret_cast<void**>(Address);
				*reinterpret_cast<void**>(Address) = nullptr;
				if (Owned) Engine->ReleaseScriptObject(Owned, MemberType);
			}
			else asVmInvokeDestruct(Address, MemberType, Engine);
		}
		if (Type->derivedFrom && (Type->derivedFrom->flags & asOBJ_SCRIPT_OBJECT)) asVmInvokeDestruct(Payload, Type->derivedFrom,Engine);
	}
    if(TaggedValue&&asValueTypeFromTag(Payload)==Type) asReleaseValueTypeTag(Payload);
}

int asVmAddRef(void* Payload)
{
	asSVmObjectHeader* Header = asVmHeaderFromPayload(Payload);
	if (!Header) return 0;
	Header->GcFlag = false;
	return static_cast<int>(Header->RefCount.atomicInc());
}

int asVmRelease(void* Payload)
{
	asSVmObjectHeader* Header = asVmHeaderFromPayload(Payload);
	if (!Header || Header->RefCount.get() == 0) return 0;
	Header->GcFlag = false;
	const asDWORD Remaining = Header->RefCount.atomicDec();
	if (Remaining > 0)
	{
		// A shutdown collector may own the last reference. Do not touch the
		// payload after draining, since it may have been destroyed by the GC.
		asCScriptEngine* Engine = Header->Engine;
		if (Engine && Header->InGc) Engine->DrainVmRetirement();
		return static_cast<int>(Remaining);
	}
	asCObjectType* Type = Header->Type;
	if (Header->WeakFlag)
	{
		Header->WeakFlag->Set(true);
		Header->WeakFlag->Release();
		Header->WeakFlag = nullptr;
	}
	asVmInvokeDestruct(Payload, Type);
	asVmFreeObject(Payload);
	return 0;
}

int asVmGetRefCount(void* Payload)
{
	asSVmObjectHeader* Header = asVmHeaderFromPayload(Payload);
	return Header ? static_cast<int>(Header->RefCount.get()) : 0;
}

void asVmSetGcFlag(void* Payload, bool Flag)
{
	if (asSVmObjectHeader* Header = asVmHeaderFromPayload(Payload)) Header->GcFlag = Flag;
}

bool asVmGetGcFlag(void* Payload)
{
	asSVmObjectHeader* Header = asVmHeaderFromPayload(Payload);
	return Header && Header->GcFlag;
}

bool asVmInvokeNativeBehaviour(void* Payload, asCObjectType* Type, asEBehaviours Behaviour, asCScriptEngine* Engine)
{
	if (!Payload || !Type || !Engine) return false;
	for (asUINT Index = 0; Index < Type->metadataBehaviours.GetLength(); ++Index)
	{
		const auto& Entry = Type->metadataBehaviours[Index];
		if (Entry.kind != Behaviour || !Entry.function) continue;
		asCScriptFunction* Function = Entry.function;
		if (Function->funcType != asFUNC_SYSTEM || !Engine->BeginVmOperation(true)) return true;
		struct FEndBehaviour
		{
			asCScriptEngine* Engine; const asCScriptEngine* Previous;
			~FEndBehaviour() { GVmCleanupEngine = Previous; Engine->EndVmOperation(); }
		} Scope{Engine, GVmCleanupEngine};
		GVmCleanupEngine = Engine;
		if (auto Interface = Engine->AcquireSystemInterface(Function))
		{
			if (Function->GetParamCount() == 0) Engine->CallObjectMethod(Payload, Interface.get(), Function);
			else if (Function->GetParamCount() == 1 && Function->parameterTypes[0].IsReference()) Engine->CallObjectMethod(Payload, Engine, Interface.get(), Function);
		}
		return true;
	}
	return false;
}

namespace
{
	template <typename Callback, typename NativeCallback>
	void ForEachVmReferenceInValue(void* Payload, asCObjectType* Type, Callback& Visit, NativeCallback& VisitNative)
	{
		if (!Payload || !Type) return;
		for (asUINT Index = 0; Index < Type->properties.GetLength(); ++Index)
		{
			asCObjectProperty* Property = Type->properties[Index];
			if (!Property || Property->type.IsReference()) continue;
			void* Address = static_cast<char*>(Payload) + Property->byteOffset;
			if (Property->type.IsObjectHandle() || Property->type.IsCallableType())
			{
				void** Slot = static_cast<void**>(Address);
				if (*Slot) Visit(*Slot, Property, Slot);
				continue;
			}
			asCObjectType* Member = CastToObjectType(Property->type.GetTypeInfo());
			if (!Member) continue;
			if (Member->flags & asOBJ_REF)
			{
				void** Slot = static_cast<void**>(Address);
				if (*Slot) Visit(*Slot, Property, Slot);
			}
			else if (Member->flags & asOBJ_SCRIPT_OBJECT) ForEachVmReferenceInValue(Address, Member, Visit, VisitNative);
			else if (Member->flags & asOBJ_GC) VisitNative(Address, Member);
		}
	}

	void ReleaseVmValueReferences(void* Payload, asCObjectType* Type, asCScriptEngine* Engine, bool IncludeNativeValues)
	{
		if (!Engine) return;
		auto Release = [Engine](void* Reference, asCObjectProperty* Property, void** Slot)
		{
			*Slot = nullptr;
			if (asCObjectType* Held = asVmTypeFromPayload(Reference)) Engine->ReleaseScriptObject(Reference, Held);
			else if (Property && Property->type.IsCallableType()) static_cast<asCScriptFunction*>(Reference)->Release();
			else if (Property) Engine->ReleaseScriptObject(Reference, Property->type.GetTypeInfo());
		};
		auto ReleaseNative = [Engine, IncludeNativeValues](void* Value, asCObjectType* Member)
		{ if (IncludeNativeValues) Engine->GcReleaseAllReferences(Value, Member); };
		ForEachVmReferenceInValue(Payload, Type, Release, ReleaseNative);
	}
}

void asVmEnumValueReferences(void* Payload, asCObjectType* Type, asCScriptEngine* Engine)
{
	if (!Engine) return;
	auto Enum = [Engine](void* Reference, asCObjectProperty* Property, void**)
	{
		if (asVmHeaderFromPayload(Reference) || (Property && Property->type.IsCallableType())
			|| (Property && Property->type.GetTypeInfo() && (Property->type.GetTypeInfo()->flags & asOBJ_GC))) Engine->GCEnumCallback(Reference);
	};
	auto EnumNative = [Engine](void* Value, asCObjectType* Member) { Engine->GcEnumReferences(Value, Member); };
	ForEachVmReferenceInValue(Payload, Type, Enum, EnumNative);
}

void asVmReleaseValueReferences(void* Payload, asCObjectType* Type, asCScriptEngine* Engine)
{
	ReleaseVmValueReferences(Payload, Type, Engine, true);
}

void asVmEnumReferences(void* Payload, asCScriptEngine* Engine)
{
	asVmEnumValueReferences(Payload, asVmTypeFromPayload(Payload), Engine);
}

void asVmReleaseAllReferences(void* Payload, asCScriptEngine* Engine)
{
	asVmReleaseValueReferences(Payload, asVmTypeFromPayload(Payload), Engine);
}

void asVmRecordConstructorCompletion(void* Payload, asCObjectType* Type)
{
	asSVmObjectHeader* Header = asVmHeaderFromPayload(Payload);
	if (!Header || !Type || !Header->Type || Type->GetEngine() != Header->Engine) return;
	if (Type != Header->Type && !Header->Type->DerivesFrom(Type)) return;
	asCObjectType* Previous = Header->LastCompletedConstructorType;
	if (Previous && Previous != Type && !Type->DerivesFrom(Previous)) return;
	Header->LastCompletedConstructorType = Type;
}


void asVmAbortValueConstruction(void* Payload,asCObjectType* Type,asUINT ConstructedMemberCount,asCScriptEngine* Engine)
{
    if(!Payload||!Type||!Engine) return;
    const asUINT Count=FMath::Min(ConstructedMemberCount,Type->localProperties.GetLength());
    for(asUINT Index=Count;Index>0;--Index)
    {
        auto* Property=Type->localProperties[Index-1];
        if(!Property||Property->type.IsReference()) continue;
        void* Address=static_cast<char*>(Payload)+Property->byteOffset;
        if(auto* Callable=CastToCallableType(Property->type.GetTypeInfo()))
        {
            if(Callable->GetStorageKind()==asECallableStorage::Compact)
            {
                auto*& Function=*static_cast<asCScriptFunction**>(Address);
                auto* Held=Function; Function=nullptr; if(Held) Held->Release();
            }
            continue;
        }
        auto* Member=CastToObjectType(Property->type.GetTypeInfo());
        if(!Member) continue;
        if(Property->type.IsObjectHandle()||(Member->flags&asOBJ_REF))
        {
            auto*& Held=*static_cast<void**>(Address); auto* Object=Held; Held=nullptr;
            if(Object) Engine->ReleaseScriptObject(Object,Member);
        }
        else asVmInvokeDestruct(Address,Member,Engine);
    }
    if(Type->GetDefinitions()&&Type->GetDefinitions()->HasValueTypeTag(*Type)
        &&asValueTypeFromTag(Payload)==Type) asReleaseValueTypeTag(Payload);
}
void asVmAbortPartialConstruction(void* Payload, asUINT ConstructedMemberCount)
{
	asSVmObjectHeader* Header = asVmHeaderFromPayload(Payload);
	if (!Header || !Header->Type) return;
	asCObjectType* Type = Header->Type;
	asCObjectType* Completed = Header->LastCompletedConstructorType;
	asCScriptEngine* Engine = Header->Engine;
	Header->LastCompletedConstructorType = nullptr;
	// Unfinished layers have no destructor body. Their populated owned fields
	// are completed members, retained only after successful construction.
	for (asCObjectType* Layer = Type; Layer && Layer != Completed && (Layer->flags & asOBJ_SCRIPT_OBJECT); Layer = Layer->derivedFrom)
	{
		TArray<asCObjectProperty*> ValueMembers;
		for (asUINT Index = 0; Index < Layer->localProperties.GetLength(); ++Index)
		{
			asCObjectProperty* Property = Layer->localProperties[Index];
			if (!Property || !Property->type.IsObject() || Property->type.IsObjectHandle()
				|| Property->type.IsReference() || Property->type.IsCallableType()) continue;
			ValueMembers.Add(Property);
		}
		const asUINT Limit = FMath::Min(Layer == Type ? ConstructedMemberCount : MAX_uint32, static_cast<asUINT>(ValueMembers.Num()));
		for (asUINT Index = Limit; Index > 0; --Index)
		{
			asCObjectProperty* Property = ValueMembers[Index - 1];
			asCObjectType* MemberType = CastToObjectType(Property->type.GetTypeInfo());
			if (!MemberType) continue;
			void* Address = static_cast<char*>(Payload) + Property->byteOffset;
			if (MemberType->flags & asOBJ_REF)
			{
				void* Owned = *static_cast<void**>(Address);
				*static_cast<void**>(Address) = nullptr;
				if (Owned && Engine) Engine->ReleaseScriptObject(Owned, MemberType);
			}
			else asVmInvokeDestruct(Address, MemberType, Engine);
		}
	}
	// Exactly one complete ancestor owns its whole member/base destructor chain.
	if (Completed) asVmInvokeDestruct(Payload, Completed);
	// Completed value members have already been destroyed; release only remaining handle slots.
	ReleaseVmValueReferences(Payload, Type, Engine, false);
	asVmFreeObject(Payload);
}

asCLockableSharedBool* asVmGetWeakFlag(void* Payload)
{
	asSVmObjectHeader* Header = asVmHeaderFromPayload(Payload);
	if (!Header) return nullptr;
	if (!Header->WeakFlag) Header->WeakFlag = asNEW(asCLockableSharedBool);
	if (Header->WeakFlag) Header->WeakFlag->AddRef();
	return Header->WeakFlag;
}

END_AS_NAMESPACE
