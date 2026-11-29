#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_scriptfunction.h"
#include "as_thread.h"

#include <thread>

namespace AngelscriptCoreTests_VM_VMContextBoundaryTests
{
namespace
{
	int32 GBoundLineHits = 0;
	int32 GBoundLineHitsB = 0;
	asCScriptFunction* GBoundInner = nullptr;

	void BoundLineCallback(asCContext* Context)
	{
		(void)Context;
		++GBoundLineHits;
	}

	void BoundLineCallbackB(asCContext* Context)
	{
		(void)Context;
		++GBoundLineHitsB;
	}

	void GenericBoundNested(asIScriptGeneric* Generic)
	{
		asIScriptContext* Outer = asGetActiveContext();
		if (!Outer || !GBoundInner)
		{
			Generic->SetReturnDWord(0);
			return;
		}
		if (Outer->PushState() != 0)
		{
			Generic->SetReturnDWord(0);
			return;
		}
		asDWORD Value = 0;
		if (Outer->Prepare(GBoundInner) == 0 && Outer->Execute() == asEXECUTION_FINISHED)
		{
			Value = Outer->GetReturnDWord();
		}
		Outer->PopState();
		Generic->SetReturnDWord(asGetActiveContext() == Outer ? Value : 0);
	}

	TUniquePtr<asCByteCodeImage> MakeConstantReturn(asCScriptFunction* Function, int32 Value)
	{
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		if (Builder.AddFunctionRequirement(*Function, Slot) != asEByteCodeImageStatus::Succeeded) return nullptr;
		if (Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, 0) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		if (Builder.Emit(asBC_SUSPEND, TConstArrayView<asSByteCodeOperand>()) != asEByteCodeImageStatus::Succeeded) return nullptr;
		asSByteCodeOperand Acc = ByteLocal(1);
		asSByteCodeOperand Imm = ByteImm32(Value);
		asSByteCodeOperand SetOps[2] = {Acc, Imm};
		if (Builder.Emit(asBC_SetV4, MakeArrayView(SetOps, 2)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		if (Builder.Emit(asBC_CpyVtoR4, MakeArrayView(&Acc, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		asSByteCodeOperand Ret = ByteImm16(0);
		if (Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		if (Builder.EndFunction() != asEByteCodeImageStatus::Succeeded) return nullptr;
		TUniquePtr<asCByteCodeImage> Image;
		if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded) return nullptr;
		return Image;
	}
}



	TEST_CASE("AngelscriptCore.VM.VMContextBoundaries.RecursionHitsStackLimitThenRecoveryNinetySeven", "[VM][VMContextBoundaries]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Recurse = Fixture.DefineFunction(TEXT("Recurse"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* Recovery = Fixture.DefineFunction(TEXT("Recovery"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		Engine.Ptr->SetEngineProperty(asEP_MAX_STACK_SIZE, 256);
		asCByteCodeImageBuilder Builder;
		asUINT RecurseSlot = 0;
		asUINT RecoverySlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Recurse, RecurseSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Recovery, RecoverySlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Recurse->GetStableKey(), Recurse->GetStableKey(), 16, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, RecurseSlot);
		CHECK((Builder.Emit(asBC_CALL, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Recovery->GetStableKey(), Recovery->GetStableKey(), 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Push = ByteImm32(97);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Recurse)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_EXCEPTION));
		REQUIRE((Context->GetExceptionString()) != nullptr);
		CHECK((Context->Prepare(Recovery)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (97));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMContextBoundaries.LineCallbackFiresWhenSetAndSilentWhenCleared", "[VM][VMContextBoundaries]")
	{
		GBoundLineHits = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = MakeConstantReturn(Run, 42);
		REQUIRE((Image.Get()) != nullptr);
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asCContext* Context = static_cast<asCContext*>(Engine.Ptr->CreateContext());
		CHECK((Context->SetLineCallback(&BoundLineCallback)) == (0));
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		const int32 EnabledHits = GBoundLineHits;
		CHECK(EnabledHits > 0);
		Context->ClearLineCallback();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((GBoundLineHits) == (EnabledHits));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMContextBoundaries.NestedNativeToScriptRestoresOuterAndReturnsSeven", "[VM][VMContextBoundaries]")
	{
		GBoundInner = nullptr;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Nested = Fixture.DefineFunction(TEXT("Nested"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* Inner = Fixture.DefineFunction(TEXT("Inner"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Nested->GetStableKey(), asFUNCTION(GenericBoundNested), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder Builder;
		asUINT NestedSlot = 0;
		asUINT InnerSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Nested, NestedSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Inner, InnerSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Inner->GetStableKey(), Inner->GetStableKey(), 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Seven = ByteImm32(7);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&Seven, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(0);
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, NestedSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Image;
		CHECK((Builder.Finish(Image)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		GBoundInner = Inner;
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Run)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (7));
		CHECK(asGetActiveContext() != Context);
		GBoundInner = nullptr;
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMContextBoundaries.TwoThreadsKeepIndependentLineCallbacks", "[VM][VMContextBoundaries]")
	{
		GBoundLineHits = 0;
		GBoundLineHitsB = 0;
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = MakeConstantReturn(Run, 42);
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		std::thread First([&]()
		{
			asCContext* Context = static_cast<asCContext*>(Engine.Ptr->CreateContext());
			Context->SetLineCallback(&BoundLineCallback);
			Context->Prepare(Run);
			Context->Execute();
			Context->Release();
		});
		std::thread Second([&]()
		{
			asCContext* Context = static_cast<asCContext*>(Engine.Ptr->CreateContext());
			Context->SetLineCallback(&BoundLineCallbackB);
			Context->Prepare(Run);
			Context->Execute();
			Context->Release();
		});
		First.join();
		Second.join();
		CHECK(GBoundLineHits > 0);
		CHECK(GBoundLineHitsB > 0);
		Snapshot->Release();
	}
}
