#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_generic.h"
#include "as_objecttype.h"
#include "as_scriptfunction.h"
#include "as_vm_object.h"
#include "HAL/PlatformProcess.h"
#include "HAL/PlatformTime.h"

#include <atomic>
#include <thread>

namespace AngelscriptCoreTests_VM_VMShutdownDrainTests
{
namespace
{
	asCScriptEngine* GDrainEngine = nullptr;
	int32 GDrainCalls = 0;
	int32 GDrainDtors = 0;
	std::atomic<bool> GDrainEntered{false};
	std::atomic<bool> GDrainRelease{false};
	std::atomic<int32> GDrainPrepareStatus{-999};

	void GenericRequestShutdown(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GDrainCalls;
		if (GDrainEngine)
		{
			GDrainEngine->ShutDownAndRelease();
		}
	}

	void GenericDrainDestruct(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GDrainDtors;
	}

	void GenericBlockUntilSignaled(asIScriptGeneric* Generic)
	{
		(void)Generic;
		++GDrainCalls;
		GDrainEntered.store(true);
		while (!GDrainRelease.load())
		{
			FPlatformProcess::Sleep(0.001f);
		}
	}

	void GenericSuspend(asIScriptGeneric* Generic)
	{
		(void)Generic;
		if (asIScriptContext* Context = asGetActiveContext())
		{
			Context->Suspend();
		}
	}

	asSByteCodeOperand DrainImm32(int32 Value)
	{
		return ByteImm32(Value);
	}

	asSByteCodeOperand DrainLocal(int32 Offset)
	{
		return ByteLocal(Offset);
	}

	bool EmitReturnFortyTwo(asCByteCodeImageBuilder& Builder, asCScriptFunction* Run)
	{
		asUINT RunSlot = 0;
		if (Builder.AddFunctionRequirement(*Run, RunSlot) != asEByteCodeImageStatus::Succeeded) return false;
		if (Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 4, 0) != asEByteCodeImageStatus::Succeeded) return false;
		asSByteCodeOperand Acc = DrainLocal(1);
		asSByteCodeOperand SetOps[2] = {Acc, DrainImm32(42)};
		if (Builder.Emit(asBC_SetV4, MakeArrayView(SetOps, 2)) != asEByteCodeImageStatus::Succeeded) return false;
		if (Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Acc, 1)) != asEByteCodeImageStatus::Succeeded) return false;
		asSByteCodeOperand Ret = ByteImm16(0);
		if (Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded) return false;
		return Builder.EndFunction() == asEByteCodeImageStatus::Succeeded;
	}
}



	TEST_CASE("AngelscriptCore.VM.VMShutdownDrain.NativeCallbackShutdownReturnsWithoutDeadlock", "[VM][VMShutdownDrain]")
	{
		GDrainEngine = nullptr;
		GDrainCalls = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Halt = Fixture.DefineFunction(TEXT("Halt"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {});
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		Engine.Ptr->AddRef();
		GDrainEngine = Engine.Ptr;
		CHECK((Engine.Ptr->BindNativeFunction(Halt->GetStableKey(), asFUNCTION(GenericRequestShutdown), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT HaltSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Halt, HaltSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, HaltSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FortyTwo = ByteImm32(42);
		asSByteCodeOperand Acc = ByteLocal(1);
		asSByteCodeOperand SetOps[2] = {Acc, FortyTwo};
		CHECK((Builder.Emit(asBC_SetV4, MakeArrayView(SetOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Acc, 1))) == (asEByteCodeImageStatus::Succeeded));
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
		CHECK((GDrainCalls) == (1));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		CHECK(Context->Prepare(Run) != 0);
		REQUIRE((Run->GetName()) != nullptr);
		Engine.Ptr->ShutDownAndRelease();
		GDrainEngine = nullptr;
		Context->Release();
		Snapshot->Release();
		Engine.Ptr = nullptr;
	}

	TEST_CASE("AngelscriptCore.VM.VMShutdownDrain.RepeatedShutdownIsIdempotentAndMetadataStaysReadable", "[VM][VMShutdownDrain]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		Engine.Ptr->AddRef();
		Engine.Ptr->ShutDownAndRelease();
		Engine.Ptr->ShutDownAndRelease();
		REQUIRE((Function->GetName()) != nullptr);
		Engine.Ptr = nullptr;
	}

	TEST_CASE("AngelscriptCore.VM.VMShutdownDrain.ShutdownRejectsNewLinkAndPrepare", "[VM][VMShutdownDrain]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		CHECK(EmitReturnFortyTwo(Builder, Run));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		Engine.Ptr->AddRef();
		Engine.Ptr->ShutDownAndRelease();
		asCExecutableSnapshot* RejectedSnapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, RejectedSnapshot)) == (asEByteCodeLinkStatus::Retired));
		CHECK((RejectedSnapshot) == nullptr);
		CHECK((0) != (Context->Prepare(Run)));
		REQUIRE((Run->GetName()) != nullptr);
		Engine.Ptr->Release();
		Engine.Ptr = nullptr;
		Context->Release();
		if (Snapshot) Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMShutdownDrain.ShutdownAbortsSuspendedAndReleasesRoot", "[VM][VMShutdownDrain]")
	{
		GDrainDtors = 0;
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("Hold"), TEXT(""), asOBJ_REF | asOBJ_GC | asOBJ_SCRIPT_OBJECT);
		asCScriptFunction* Dtor = Fixture.DefineFunction(TEXT("Destruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type);
		CHECK((Fixture.Set->AddBehaviour(*Type, asBEHAVE_DESTRUCT, *Dtor)) == (asEDefinitionResult::Succeeded));
		asCScriptFunction* Yield = Fixture.DefineFunction(TEXT("Yield"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {});
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericDrainDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Yield->GetStableKey(), asFUNCTION(GenericSuspend), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT TypeSlot = 0;
		asUINT YieldSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddTypeRequirement(*Type, TypeSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Yield, YieldSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 16, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Obj = DrainLocal(2);
		CHECK((Builder.Emit(asBC_PSF, MakeArrayView(&Obj, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand AllocOps[2] = {ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot), DrainImm32(0)};
		CHECK((Builder.Emit(asBC_ALLOC, MakeArrayView(AllocOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeFrameDescriptor Frame;
		Frame.LocalDwords = 16;
		Frame.InitializedObjectSlots.Add(2);
		CHECK((Builder.SetFrameDescriptor(Frame)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeCleanupAction Cleanup;
		Cleanup.Kind = asEByteCodeCleanupKind::DestroyObject;
		Cleanup.Path = asEByteCodeCleanupPath::Exception;
		Cleanup.InstructionIndex = 1;
		Cleanup.FrameOffset = 2;
		Cleanup.TypeSlot = TypeSlot;
		CHECK((Builder.AddCleanupAction(Cleanup)) == (asEByteCodeImageStatus::Succeeded));
		Cleanup.Path = asEByteCodeCleanupPath::Normal;
		Cleanup.InstructionIndex = 3;
		CHECK((Builder.AddCleanupAction(Cleanup)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, YieldSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand FreeOps[2] = {Obj, ByteSlot(asEByteCodeOperandKind::TypeSlot, TypeSlot)};
		CHECK((Builder.Emit(asBC_FREE, MakeArrayView(FreeOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Acc = DrainLocal(1);
		asSByteCodeOperand SetOps[2] = {Acc, DrainImm32(1)};
		CHECK((Builder.Emit(asBC_SetV4, MakeArrayView(SetOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Acc, 1))) == (asEByteCodeImageStatus::Succeeded));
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
		CHECK((GDrainDtors) == (0));
		Engine.Ptr->AddRef();
		Engine.Ptr->ShutDownAndRelease();
		CHECK((Context->Abort()) == (0));
		CHECK((Context->GetState() == asEXECUTION_ABORTED || Context->GetState() == asEXECUTION_EXCEPTION));
		Engine.Ptr->GarbageCollect();
		CHECK((GDrainDtors) == (1));
		Context->Release();
		if (Snapshot) Snapshot->Release();
		Engine.Ptr->Release();
		Engine.Ptr = nullptr;
	}

	TEST_CASE("AngelscriptCore.VM.VMShutdownDrain.RetainedObjectDelaysDestroyUntilFinalRelease", "[VM][VMShutdownDrain]")
	{
		GDrainDtors = 0;
		FDetachedDefinitionFixture Fixture;
		asCObjectType* Type = Fixture.DefineType(TEXT("Hold"), TEXT(""), asOBJ_REF | asOBJ_GC | asOBJ_SCRIPT_OBJECT);
		asCScriptFunction* Dtor = Fixture.DefineFunction(TEXT("Destruct"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {}, Type);
		CHECK((Fixture.Set->AddBehaviour(*Type, asBEHAVE_DESTRUCT, *Dtor)) == (asEDefinitionResult::Succeeded));
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Dtor->GetStableKey(), asFUNCTION(GenericDrainDestruct), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		void* Object = asVmAllocateObject(Type);
		REQUIRE((Object) != nullptr);
		Engine.Ptr->AddRef();
		Engine.Ptr->ShutDownAndRelease();
		CHECK((GDrainDtors) == (0));
		asVmRelease(Object);
		Engine.Ptr->GarbageCollect();
		CHECK((GDrainDtors) == (1));
		Engine.Ptr->Release();
		Engine.Ptr = nullptr;
	}

	TEST_CASE("AngelscriptCore.VM.VMShutdownDrain.ConcurrentPrepareVersusShutdownIsCoherent", "[VM][VMShutdownDrain]")
	{
		GDrainPrepareStatus.store(-999);
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCByteCodeImageBuilder Builder;
		CHECK(EmitReturnFortyTwo(Builder, Run));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asCScriptEngine* Raw = Engine.Ptr;
		Raw->AddRef();
		std::thread Worker([&]()
		{
			asIScriptContext* Context = Raw->CreateContext();
			GDrainPrepareStatus.store(Context->Prepare(Run));
			Context->Release();
		});
		Raw->ShutDownAndRelease();
		Worker.join();
		asIScriptContext* After = Raw->CreateContext();
		CHECK((0) != (After->Prepare(Run)));
		After->Release();
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asLinkByteCodeImage(*Raw, *Image, Failed)) == (asEByteCodeLinkStatus::Retired));
		if (Snapshot) Snapshot->Release();
		Engine.Ptr->Release();
		Engine.Ptr = nullptr;
	}

	TEST_CASE("AngelscriptCore.VM.VMShutdownDrain.BlockedNativeReleasedBySignalWithoutEarlyComplete", "[VM][VMShutdownDrain]")
	{
		GDrainCalls = 0;
		GDrainEntered.store(false);
		GDrainRelease.store(false);
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Block = Fixture.DefineFunction(TEXT("Block"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttVoid), {});
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Block->GetStableKey(), asFUNCTION(GenericBlockUntilSignaled), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT BlockSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Block, BlockSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, BlockSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Acc = DrainLocal(1);
		asSByteCodeOperand SetOps[2] = {Acc, DrainImm32(42)};
		CHECK((Builder.Emit(asBC_SetV4, MakeArrayView(SetOps, 2))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Acc, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asCScriptEngine* Raw = Engine.Ptr;
		Raw->AddRef();
		std::atomic<int> ExecResult{-1};
		std::thread Worker([&]()
		{
			asIScriptContext* Context = Raw->CreateContext();
			Context->Prepare(Run);
			ExecResult.store(Context->Execute());
			Context->Release();
		});
		const double Start = FPlatformTime::Seconds();
		while (!GDrainEntered.load() && FPlatformTime::Seconds() - Start < 5.0)
		{
			FPlatformProcess::Sleep(0.001f);
		}
		CHECK(GDrainEntered.load());
		Raw->ShutDownAndRelease();
		CHECK((ExecResult.load()) == (-1));
		GDrainRelease.store(true);
		Worker.join();
		CHECK((ExecResult.load()) == (asEXECUTION_FINISHED));
		CHECK((GDrainCalls) == (1));
		if (Snapshot) Snapshot->Release();
		Engine.Ptr->Release();
		Engine.Ptr = nullptr;
	}
}
