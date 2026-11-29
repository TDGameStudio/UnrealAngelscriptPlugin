#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_datatype.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_scriptfunction.h"
#include "as_vm_object.h"

#include <atomic>
#include <thread>

namespace AngelscriptCoreTests_VM_VMRootLifetimeTests
{
namespace
{
	int32 GRootDtor = 0;
	int32 GRootCtor = 0;
	asCScriptFunction* GRootInner = nullptr;
	asCScriptEngine* GRootEngine = nullptr;
	asCObjectType* GRootType = nullptr;

	void GenericRootDestruct(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GRootDtor;
	}

	void GenericRootConstruct(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GRootCtor;
	}

	void GenericRootThrow(asIScriptGeneric* Generic)
	{
		(void)Generic;
		if (asIScriptContext* Context = asGetActiveContext())
		{
			Context->SetException("ctor-fail");
		}
	}

	void GenericRootSuspend(asIScriptGeneric* Generic)
	{
		(void)Generic;
		if (asIScriptContext* Context = asGetActiveContext())
		{
			Context->Suspend();
		}
	}

	void GenericRootCollect(asIScriptGeneric* Generic)
	{
		if (asIScriptEngine* Engine = Generic->GetEngine())
		{
			Engine->GarbageCollect(asGC_FULL_CYCLE);
			Engine->GarbageCollect(asGC_ONE_STEP);
		}
	}

	asCObjectType* DefineRootNode(FDetachedDefinitionFixture& Fixture, const TCHAR* Name, asCScriptFunction*& OutDtor)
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

	void DisableRootLifetimeAutoGc(asCScriptEngine* Engine)
	{
		Engine->SetEngineProperty(asEP_AUTO_GARBAGE_COLLECT, 0);
	}
}



	TEST_CASE("AngelscriptCore.VM.VMRootLifetime.SuspendedCycleSurvivesGcThenAbortFinalizesOnce", "[VM][VMRootLifetime]")
	{
		GRootDtor = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Dtor = nullptr;
		asCObjectType* Type = DefineRootNode(Fixture, TEXT("YieldNode"), Dtor);
		asCScriptFunction* Yield = Fixture.DefineFunction(TEXT("Yield"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {});
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		REQUIRE((Type) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		const int32 NextOffset = Type->localProperties.GetLength() ? Type->localProperties[0]->byteOffset : 0;
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		DisableRootLifetimeAutoGc(Engine.Ptr);
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericRootDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Yield->GetStableKey(), asFUNCTION(GenericRootSuspend), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT YieldSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Yield, YieldSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, 0)) == (asEByteCodeImageStatus::Succeeded));
        // This local owns the allocation across suspension. Declare its typed
        // lifetime explicitly; raw pointer bits never imply an owned reference.
        asSByteCodeFrameDescriptor Frame;
        Frame.LocalDwords=16; Frame.InitializedObjectSlots.Add(2);
        CHECK((Builder.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
        asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
        asSByteCodeCleanupAction Init;
        Init.Kind=asEByteCodeCleanupKind::DestroyObject;
        Init.Path=asEByteCodeCleanupPath::Exception; Init.FrameOffset=2;
        Init.TypeSlot=TypeSlot; Init.InstructionIndex=Builder.GetInstructionCount()-1;
        CHECK((Builder.AddCleanupAction(Init)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Offset = ByteImm16(static_cast<int16>(NextOffset));
		CHECK((Builder.Emit(asBC_ADDSi, MakeArrayView(&Offset, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand RefType = ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot);
		CHECK((Builder.Emit(asBC_REFCPY, MakeArrayView(&RefType, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand YieldCall = ByteSlot(asEByteCodeOperandKind::FunctionSlot, YieldSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&YieldCall, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_SUSPEND, TConstArrayView<asSByteCodeOperand>())) == (asEByteCodeImageStatus::Succeeded));
        asSByteCodeOperand Free[2]={Obj,ByteSlot(asEByteCodeOperandKind::TypeSlot,TypeSlot)};
        CHECK((Builder.Emit(asBC_FREE,MakeArrayView(Free))) == (asEByteCodeImageStatus::Succeeded));
        asSByteCodeCleanupAction Done=Init;
        Done.Path=asEByteCodeCleanupPath::Normal; Done.InstructionIndex=Builder.GetInstructionCount()-1;
        CHECK((Builder.AddCleanupAction(Done)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Zero = ByteImm32(0);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Zero, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_SUSPENDED));
		CHECK((GRootDtor) == (0));
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GRootDtor) == (0));
		Engine.Ptr->GarbageCollect(asGC_ONE_STEP);
		CHECK((GRootDtor) == (0));
		Context->Abort();
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GRootDtor) == (1));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMRootLifetime.ConcurrentAddRefReleaseFinalizesOnce", "[VM][VMRootLifetime]")
	{
		GRootDtor = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Dtor = nullptr;
		asCObjectType* Type = DefineRootNode(Fixture, TEXT("RaceNode"), Dtor);
		asCDataType ReturnType = asCDataType::CreateObjectHandle(Type, false);
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, ReturnType, {});
		REQUIRE((Type) != nullptr);
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		DisableRootLifetimeAutoGc(Engine.Ptr);
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericRootDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_LOADOBJ, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(0);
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
		Engine.Ptr->AddRefScriptObject(Object, Type);
		std::thread First([&]()
		{
			for (int32 Index = 0; Index < 1000; ++Index)
			{
				Engine.Ptr->AddRefScriptObject(Object, Type);
				Engine.Ptr->ReleaseScriptObject(Object, Type);
			}
		});
		std::thread Second([&]()
		{
			for (int32 Index = 0; Index < 1000; ++Index)
			{
				Engine.Ptr->AddRefScriptObject(Object, Type);
				Engine.Ptr->ReleaseScriptObject(Object, Type);
			}
		});
		First.join();
		Second.join();
		CHECK((GRootDtor) == (0));
		Engine.Ptr->ReleaseScriptObject(Object, Type);
		Engine.Ptr->ReleaseScriptObject(Object, Type);
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GRootDtor) == (1));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMRootLifetime.FailedConstructorIsNotCollectedAsComplete", "[VM][VMRootLifetime]")
	{
		GRootDtor = 0;
		GRootCtor = 0;
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("Broken"), TEXT(""), asOBJ_REF | asOBJ_GC | asOBJ_SCRIPT_OBJECT);
		asCScriptFunction* Ctor = Fixture.DefineFunction(
			TEXT("Construct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type);
		asCScriptFunction* Dtor = Fixture.DefineFunction(
			TEXT("Destruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type);
		CHECK((Fixture.Set->AddBehaviour(*Type, asBEHAVE_CONSTRUCT, *Ctor)) == (asEDefinitionResult::Succeeded));
		CHECK((Fixture.Set->AddBehaviour(*Type, asBEHAVE_DESTRUCT, *Dtor)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		DisableRootLifetimeAutoGc(Engine.Ptr);
		CHECK((Engine.Ptr->BindNativeFunction(Ctor->GetStableKey(), asFUNCTION(GenericRootThrow), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericRootDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT CtorSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Ctor, CtorSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand PtrLocal = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&PtrLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_PshVPtr, MakeArrayView(&PtrLocal, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, CtorSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Zero = ByteImm32(0);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Zero, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_EXCEPTION));
		CHECK((GRootCtor) == (0));
		CHECK((GRootDtor) == (0));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMRootLifetime.TwoEnginesKeepIndependentRoots", "[VM][VMRootLifetime]")
	{
		GRootDtor = 0;
		FDetachedDefinitionFixture FixtureA;
		asCScriptFunction* DtorA = nullptr;
		asCObjectType* TypeA = DefineRootNode(FixtureA, TEXT("EngineANode"), DtorA);
		asCDataType ReturnA = asCDataType::CreateObjectHandle(TypeA, false);
		asCScriptFunction* RunA = FixtureA.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, ReturnA, {});
		CHECK(FixtureA.FinalizeAndFreeze());
		FDetachedDefinitionFixture FixtureB;
		asCScriptFunction* DtorB = nullptr;
		asCObjectType* TypeB = DefineRootNode(FixtureB, TEXT("EngineBNode"), DtorB);
		asCScriptFunction* RunB = FixtureB.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FixtureB.Set->Primitive(ttInt), {});
		CHECK(FixtureB.FinalizeAndFreeze());
		FNativeEngineOwner EngineA;
		FNativeEngineOwner EngineB;
		CHECK((EngineA.Ptr->RegisterExternalDefinitions(FixtureA.TakeSet())) == (asERegistrationResult::Succeeded));
		CHECK((EngineB.Ptr->RegisterExternalDefinitions(FixtureB.TakeSet())) == (asERegistrationResult::Succeeded));
		DisableRootLifetimeAutoGc(EngineA.Ptr);
		DisableRootLifetimeAutoGc(EngineB.Ptr);
		CHECK((EngineA.Ptr->BindNativeFunction(DtorA->GetStableKey(), asFUNCTION(GenericRootDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*TypeA, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*RunA, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(RunA->GetStableKey(), RunA->GetStableKey(), 16, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_LOADOBJ, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*EngineA.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = EngineA.Ptr->CreateContext();
		CHECK((Context->Prepare(RunA)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		void* Root = Context->GetReturnAddress();
		REQUIRE((Root) != nullptr);
		EngineA.Ptr->AddRefScriptObject(Root, TypeA);
		EngineB.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GRootDtor) == (0));
		EngineA.Ptr->ReleaseScriptObject(Root, TypeA);
		EngineA.Ptr->ReleaseScriptObject(Root, TypeA);
		EngineA.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GRootDtor) == (1));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMRootLifetime.NestedNativeCollectLeavesInnerRootUntilUnwind", "[VM][VMRootLifetime]")
	{
		GRootDtor = 0;
		GRootInner = nullptr;
		GRootEngine = nullptr;
		GRootType = nullptr;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Dtor = nullptr;
		asCObjectType* Type = DefineRootNode(Fixture, TEXT("NestedNode"), Dtor);
		asCDataType ReturnType = asCDataType::CreateObjectHandle(Type, false);
		asCScriptFunction* Inner = Fixture.DefineFunction(TEXT("Inner"), TEXT(""), asFUNC_SCRIPT, ReturnType, {});
		asCScriptFunction* Collect = Fixture.DefineFunction(TEXT("Collect"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {});
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		DisableRootLifetimeAutoGc(Engine.Ptr);
		GRootEngine = Engine.Ptr;
		GRootType = Type;
		GRootInner = Inner;
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericRootDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Collect->GetStableKey(), asFUNCTION(GenericRootCollect), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT InnerSlot = 0;
		asUINT CollectSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Inner, InnerSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Collect, CollectSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Inner->GetStableKey(), Inner->GetStableKey(), 16, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = ByteLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), ByteImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand CollectCall = ByteSlot(asEByteCodeOperandKind::FunctionSlot, CollectSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&CollectCall, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeOps[2] = {Obj, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand InnerCall = ByteSlot(asEByteCodeOperandKind::FunctionSlot, InnerSlot);
		CHECK((Builder.Emit(asBC_CALL, MakeArrayView(&InnerCall, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Zero = ByteImm32(0);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Zero, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((GRootDtor) == (0));
		Engine.Ptr->GarbageCollect(asGC_FULL_CYCLE);
		CHECK((GRootDtor) == (1));
		Context->Release();
		Snapshot->Release();
		GRootInner = nullptr;
		GRootEngine = nullptr;
		GRootType = nullptr;
	}
}
