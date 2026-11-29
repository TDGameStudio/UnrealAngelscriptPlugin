#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptfunction.h"
#include "as_scriptobject.h"

namespace AngelscriptCoreTests_VM_VMGCTests
{
namespace
{
	int32 GGcDtorCount = 0;

	void GenericGcDestruct(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GGcDtorCount;
	}

	void GenericGcCollect(asIScriptGeneric* Generic)
	{
		if (asIScriptEngine* Engine = Generic->GetEngine())
		{
			Engine->GarbageCollect(asGC_FULL_CYCLE);
		}
	}

	asCObjectType* DefineGcNode(FDetachedDefinitionFixture& Fixture, const TCHAR* Name, asCScriptFunction*& OutDtor)
	{
		asCObjectType* Type = Fixture.DefineType(Name, TEXT(""), asOBJ_REF | asOBJ_GC | asOBJ_SCRIPT_OBJECT);
		if (!Type) return nullptr;
		asCObjectProperty* Next = nullptr;
		if (Fixture.Set->AddProperty(*Type, "Next", asCDataType::CreateObjectHandle(Type, false), Next) != asEDefinitionResult::Succeeded)
		{
			return nullptr;
		}
		OutDtor = Fixture.DefineFunction(TEXT("Destruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type);
		if (!OutDtor) return nullptr;
		if (Fixture.Set->AddBehaviour(*Type, asBEHAVE_DESTRUCT, *OutDtor) != asEDefinitionResult::Succeeded)
		{
			return nullptr;
		}
		return Type;
	}

	void DisableGcAutoGc(asCScriptEngine* Engine)
	{
		Engine->SetEngineProperty(asEP_AUTO_GARBAGE_COLLECT, 0);
	}
}



	TEST_CASE("AngelscriptCore.VM.VMGC.EngineGarbageCollectAfterExecution", "[VM][VMGC]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		Builder.AddFunctionRequirement(*Function, Slot);
		Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, ByteArgumentDwords(*Function));
		asSByteCodeOperand Push = ByteImm32(42);
		Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Function));
		Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		Builder.EndFunction();
		TUniquePtr<asCByteCodeImage> Image;
		Builder.Finish(Image);
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		asUINT Current = 0;
		Engine.Ptr->GetGCStatistics(&Current, nullptr, nullptr, nullptr, nullptr);
		Engine.Ptr->GarbageCollect();
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMGC.UnrootedSelfCycleFinalizesOnce", "[VM][VMGC]")
	{
		GGcDtorCount = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Dtor = nullptr;
		asCObjectType* Type = DefineGcNode(Fixture, TEXT("SelfNode"), Dtor);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		REQUIRE((Type) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		const int32 NextOffset = Type->localProperties.GetLength() ? Type->localProperties[0]->byteOffset : 0;
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		DisableGcAutoGc(Engine.Ptr);
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericGcDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Offset = ByteImm16(static_cast<int16>(NextOffset));
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&Offset, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand RefType = ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot);
		CHECK((Builder.Emit(asBC_REFCPY, MakeArrayView(&RefType, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeOps[2] = {Obj, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Zero = ByteImm32(0);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Zero, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((GGcDtorCount) == (0));
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GGcDtorCount) == (1));
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GGcDtorCount) == (1));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMGC.UnrootedTwoNodeCycleFinalizesEachOnce", "[VM][VMGC]")
	{
		GGcDtorCount = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Dtor = nullptr;
		asCObjectType* Type = DefineGcNode(Fixture, TEXT("PairNode"), Dtor);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		REQUIRE((Type) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		const int32 NextOffset = Type->localProperties.GetLength() ? Type->localProperties[0]->byteOffset : 0;
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		DisableGcAutoGc(Engine.Ptr);
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericGcDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Left = ByteLocal(2);
		asSByteCodeOperand Right = ByteLocal(4);
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Left, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Right, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Offset = ByteImm16(static_cast<int16>(NextOffset));
		asSByteCodeOperand RefType = ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot);
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Right, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Left, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&Offset, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_REFCPY, MakeArrayView(&RefType, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Left, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Right, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&Offset, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_REFCPY, MakeArrayView(&RefType, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeLeft[2] = {Left, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		asSByteCodeOperand FreeRight[2] = {Right, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeLeft, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeRight, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Zero = ByteImm32(0);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Zero, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((GGcDtorCount) == (0));
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GGcDtorCount) == (2));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMGC.RootedCycleSurvivesThenDies", "[VM][VMGC]")
	{
		GGcDtorCount = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Dtor = nullptr;
		asCObjectType* Type = DefineGcNode(Fixture, TEXT("RootNode"), Dtor);
		asCDataType ReturnType = asCDataType::CreateObjectHandle(Type, false);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, ReturnType, {});
		REQUIRE((Type) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		const int32 NextOffset = Type->localProperties.GetLength() ? Type->localProperties[0]->byteOffset : 0;
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		DisableGcAutoGc(Engine.Ptr);
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericGcDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Offset = ByteImm16(static_cast<int16>(NextOffset));
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&Offset, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand RefType = ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot);
		CHECK((Builder.Emit(asBC_REFCPY, MakeArrayView(&RefType, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_LOADOBJ, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		void* Root = Context->GetReturnAddress();
		REQUIRE((Root) != nullptr);
		Engine.Ptr->AddRefScriptObject(Root, Type);
		CHECK((GGcDtorCount) == (0));
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GGcDtorCount) == (0));
		Engine.Ptr->ReleaseScriptObject(Root, Type);
		Engine.Ptr->ReleaseScriptObject(Root, Type);
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GGcDtorCount) == (1));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMGC.WeakRefValidThenInvalidAfterCollection", "[VM][VMGC]")
	{
		GGcDtorCount = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Dtor = nullptr;
		asCObjectType* Type = DefineGcNode(Fixture, TEXT("WeakNode"), Dtor);
		asCDataType ReturnType = asCDataType::CreateObjectHandle(Type, false);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, ReturnType, {});
		REQUIRE((Type) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		DisableGcAutoGc(Engine.Ptr);
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericGcDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_LOADOBJ, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		void* Object = Context->GetReturnAddress();
		REQUIRE((Object) != nullptr);
		asILockableSharedBool* Flag = Engine.Ptr->GetWeakRefFlagOfScriptObject(Object, Type);
		REQUIRE((Flag) != nullptr);
		CHECK_FALSE((Flag->Get()));
		asILockableSharedBool* Copied = Engine.Ptr->GetWeakRefFlagOfScriptObject(Object, Type);
		CHECK(Copied == Flag);
		Engine.Ptr->ReleaseScriptObject(Object, Type);
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GGcDtorCount) == (1));
		CHECK(Flag->Get());
		CHECK(Copied->Get());
		Flag->Release();
		Copied->Release();
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMGC.RefCpyVBalancesAddRefRelease", "[VM][VMGC]")
	{
		GGcDtorCount = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Dtor = nullptr;
		asCObjectType* Type = DefineGcNode(Fixture, TEXT("CopyNode"), Dtor);
		asCDataType ReturnType = asCDataType::CreateObjectHandle(Type, false);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, ReturnType, {});
		REQUIRE((Type) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		DisableGcAutoGc(Engine.Ptr);
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericGcDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Src = ByteLocal(2);
		asSByteCodeOperand Dst = ByteLocal(4);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Src, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_ClrVPtr, MakeArrayView(&Dst, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Src, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand CopyOps[2] = {Dst, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		CHECK((Builder.Emit(asBC_RefCpyV, MakeArrayView(CopyOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeSrc[2] = {Src, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeSrc, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_LOADOBJ, MakeArrayView(&Dst, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		void* Copied = Context->GetReturnAddress();
		REQUIRE((Copied) != nullptr);
		CHECK((GGcDtorCount) == (0));
		Engine.Ptr->ReleaseScriptObject(Copied, Type);
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GGcDtorCount) == (1));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMGC.PreparedContextRootsLiveObject", "[VM][VMGC]")
	{
		GGcDtorCount = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Dtor = nullptr;
		asCObjectType* Type = DefineGcNode(Fixture, TEXT("LiveNode"), Dtor);
		asCScriptFunction* Collect = Fixture.DefineFunction(TEXT("Collect"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {});
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		REQUIRE((Type) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		DisableGcAutoGc(Engine.Ptr);
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericGcDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Collect->GetStableKey(), asFUNCTION(GenericGcCollect), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT CollectSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Collect, CollectSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, CollectSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeOps[2] = {Obj, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Zero = ByteImm32(0);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Zero, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((GGcDtorCount) == (0));
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GGcDtorCount) == (1));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMGC.FullAndIncrementalReachSameDestructorSet", "[VM][VMGC]")
	{
		GGcDtorCount = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Dtor = nullptr;
		asCObjectType* Type = DefineGcNode(Fixture, TEXT("StepNode"), Dtor);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		REQUIRE((Type) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		const int32 NextOffset = Type->localProperties.GetLength() ? Type->localProperties[0]->byteOffset : 0;
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		DisableGcAutoGc(Engine.Ptr);
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericGcDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Offset = ByteImm16(static_cast<int16>(NextOffset));
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&Offset, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand RefType = ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot);
		CHECK((Builder.Emit(asBC_REFCPY, MakeArrayView(&RefType, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeOps[2] = {Obj, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Zero = ByteImm32(0);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Zero, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((GGcDtorCount) == (0));
		int32 Steps = 0;
		while (Steps < 1024 && GGcDtorCount == 0)
		{
			Engine.Ptr->GarbageCollect(asGC_ONE_STEP);
			++Steps;
		}
		CHECK((GGcDtorCount) == (1));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMGC.DelegateCaptureCycleIsReclaimed", "[VM][VMGC]")
	{
		GGcDtorCount = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Dtor = nullptr;
		asCObjectType* Type = DefineGcNode(Fixture, TEXT("DelegNode"), Dtor);
		asCScriptFunction* Value = Fixture.DefineFunction(TEXT("Value"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {}, Type);
		asCDataType ReturnType = asCDataType::CreateObjectHandle(Type, false);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, ReturnType, {});
		REQUIRE((Type) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		const int32 NextOffset = Type->localProperties.GetLength() ? Type->localProperties[0]->byteOffset : 0;
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		DisableGcAutoGc(Engine.Ptr);
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericGcDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		asUINT ValueSlot = 0;
		Builder.AddFunctionRequirement(*Value, ValueSlot);
		Builder.BeginFunction(Value->GetStableKey(), Value->GetStableKey(), 4, ByteArgumentDwords(*Value));
		asSByteCodeOperand FortyTwo = ByteImm32(42);
		Builder.Emit(asBC_PshC4, MakeArrayView(&FortyTwo, 1));
		asSByteCodeOperand Ret = ByteImm16(ByteArgumentDwords(*Value));
		Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1));
		Builder.EndFunction();
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, ByteArgumentDwords(*Run))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_LOADOBJ, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand RunRet = ByteImm16(ByteArgumentDwords(*Run));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&RunRet, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		void* Object = Context->GetReturnAddress();
		REQUIRE((Object) != nullptr);
		asIScriptFunction* Delegate = Engine.Ptr->CreateDelegate(Value, Object);
		REQUIRE((Delegate) != nullptr);
		void** Slot = reinterpret_cast<void**>(static_cast<char*>(Object) + NextOffset);
		*Slot = Delegate;
		Delegate->AddRef();
		Engine.Ptr->ReleaseScriptObject(Object, Type);
		Delegate->Release();
		CHECK((GGcDtorCount) == (0));
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GGcDtorCount) == (1));
		Context->Release();
		Snapshot->Release();
	}
}
