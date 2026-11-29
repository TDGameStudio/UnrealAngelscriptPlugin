#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_callfunc.h"
#include "as_generic.h"
#include "as_scriptfunction.h"

namespace AngelscriptCoreTests_VM_VMExecutableOwnershipTests
{
namespace
{
	int32 GOwnershipNativeCalls = 0;

	void OwnershipGenericAdd(asIScriptGeneric* Generic)
	{
		const int32 A = static_cast<int32>(Generic->GetArgDWord(0));
		const int32 B = static_cast<int32>(Generic->GetArgDWord(1));
		++GOwnershipNativeCalls;
		Generic->SetReturnDWord(static_cast<asDWORD>(A + B));
	}

	asSDefinitionParameter MakeOwnershipIntParam(const char* Name)
	{
		asSDefinitionParameter Param;
		Param.Name = Name;
		return Param;
	}
}



	static TUniquePtr<asCByteCodeImage> MakeReturn42(asCScriptFunction* Function)
	{
		asCByteCodeImageBuilder Builder;
		asUINT Slot = 0;
		if (Builder.AddFunctionRequirement(*Function, Slot) != asEByteCodeImageStatus::Succeeded) return nullptr;
		if (Builder.BeginFunction(Function->GetStableKey(), Function->GetStableKey(), 4, 0) != asEByteCodeImageStatus::Succeeded)
		{
			return nullptr;
		}
		asSByteCodeOperand Push = ByteImm32(42);
		if (Builder.Emit(asBC_PshC4, MakeArrayView(&Push, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		asSByteCodeOperand Ret = ByteImm16(0);
		if (Builder.Emit(asBC_RET, MakeArrayView(&Ret, 1)) != asEByteCodeImageStatus::Succeeded) return nullptr;
		if (Builder.EndFunction() != asEByteCodeImageStatus::Succeeded) return nullptr;
		TUniquePtr<asCByteCodeImage> Image;
		if (Builder.Finish(Image) != asEByteCodeImageStatus::Succeeded) return nullptr;
		return Image;
	}


	TEST_CASE("AngelscriptCore.VM.VMExecutableOwnership.ScriptFortyTwoLeavesFrozenDeclarationUnchanged", "[VM][VMExecutableOwnership]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		CHECK((Function->scriptData) == nullptr);
		CHECK((Function->sysFuncIntf) == nullptr);
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = MakeReturn42(Function);
		REQUIRE((Image.Get()) != nullptr);
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		REQUIRE((Snapshot) != nullptr);
		CHECK(Snapshot->FindFunction(Function->GetStableKey()) == Function);
		asCExecutableFunction* Executable = Snapshot->FindExecutable(Function->GetStableKey());
		REQUIRE((Executable) != nullptr);
		CHECK(Executable->Declaration == Function);
		REQUIRE((Executable->scriptData) != nullptr);
		CHECK(Executable->scriptData->byteCode.GetLength() > 0);
		CHECK((Function->scriptData) == nullptr);
		CHECK((Function->sysFuncIntf) == nullptr);
		asCContext* Context = static_cast<asCContext*>(Engine.Ptr->CreateContext());
		REQUIRE((Context) != nullptr);
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		CHECK((Function->scriptData == nullptr || Function->scriptData->byteCode.GetLength() == 0));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMExecutableOwnership.NativeTwentyPlusTwentyTwoLeavesSysFuncIntfUnchanged", "[VM][VMExecutableOwnership]")
	{
		GOwnershipNativeCalls = 0;
		FDetachedDefinitionFixture Fixture;
		asSDefinitionParameter Params[2] = { MakeOwnershipIntParam("a"), MakeOwnershipIntParam("b") };
		Params[0].Type = Fixture.Set->Primitive(ttInt);
		Params[1].Type = Fixture.Set->Primitive(ttInt);
		asCScriptFunction* Add = Fixture.DefineFunction(
			TEXT("Add"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(Params, 2));
		asCScriptFunction* Run = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		CHECK((Add->sysFuncIntf) == nullptr);
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Add->GetStableKey(), asFUNCTION(OwnershipGenericAdd), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((Add->sysFuncIntf) == nullptr);
		asCByteCodeImageBuilder Builder;
		asUINT AddSlot = 0;
		asUINT RunSlot = 0;
		CHECK((Builder.AddFunctionRequirement(*Add, AddSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.AddFunctionRequirement(*Run, RunSlot)) == (asEByteCodeImageStatus::Succeeded));
		CHECK((Builder.BeginFunction(Run->GetStableKey(), Run->GetStableKey(), 8, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand RightOp = ByteImm32(22);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&RightOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand LeftOp = ByteImm32(20);
		CHECK((Builder.Emit(asBC_PshC4, MakeArrayView(&LeftOp, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Call = ByteSlot(asEByteCodeOperandKind::FunctionSlot, AddSlot);
		CHECK((Builder.Emit(asBC_CALLSYS, MakeArrayView(&Call, 1))) == (asEByteCodeImageStatus::Succeeded));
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
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		CHECK((Add->sysFuncIntf) == nullptr);
		CHECK((Run->scriptData) == nullptr);
		CHECK((GOwnershipNativeCalls) == (1));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMExecutableOwnership.ForeignAndUnlinkedPrepareReject", "[VM][VMExecutableOwnership]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asCContext* Context = static_cast<asCContext*>(Engine.Ptr->CreateContext());
		CHECK((0) != (Context->Prepare(Function)));
		TUniquePtr<asCByteCodeImage> Image = MakeReturn42(Function);
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((0) != (Context->Prepare(static_cast<asIScriptFunction*>(nullptr))));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMExecutableOwnership.TwoEnginesKeepIndependentExecutableStorage", "[VM][VMExecutableOwnership]")
	{
		FDetachedDefinitionFixture FirstFixture;
		asCScriptFunction* FirstFn = FirstFixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, FirstFixture.Set->Primitive(ttInt), {});
		CHECK(FirstFixture.FinalizeAndFreeze());
		FDetachedDefinitionFixture SecondFixture;
		asCScriptFunction* SecondFn = SecondFixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, SecondFixture.Set->Primitive(ttInt), {});
		CHECK(SecondFixture.FinalizeAndFreeze());
		CHECK(FirstFn->GetStableKey() == SecondFn->GetStableKey());
		FNativeEngineOwner FirstEngine;
		FNativeEngineOwner SecondEngine;
		CHECK((FirstEngine.Ptr->RegisterExternalDefinitions(FirstFixture.TakeSet())) == (asERegistrationResult::Succeeded));
		CHECK((SecondEngine.Ptr->RegisterExternalDefinitions(SecondFixture.TakeSet())) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> FirstImage = MakeReturn42(FirstFn);
		TUniquePtr<asCByteCodeImage> SecondImage = MakeReturn42(SecondFn);
		asCExecutableSnapshot* FirstSnap = nullptr;
		asCExecutableSnapshot* SecondSnap = nullptr;
		CHECK((asLinkByteCodeImage(*FirstEngine.Ptr, *FirstImage, FirstSnap)) == (asEByteCodeLinkStatus::Succeeded));
		CHECK((asLinkByteCodeImage(*SecondEngine.Ptr, *SecondImage, SecondSnap)) == (asEByteCodeLinkStatus::Succeeded));
		asCExecutableFunction* FirstExec = FirstSnap->FindExecutable(FirstFn->GetStableKey());
		asCExecutableFunction* SecondExec = SecondSnap->FindExecutable(SecondFn->GetStableKey());
		REQUIRE((FirstExec) != nullptr);
		REQUIRE((SecondExec) != nullptr);
		CHECK(FirstExec != SecondExec);
		CHECK(FirstExec->scriptData != SecondExec->scriptData);
		asIScriptContext* FirstCtx = FirstEngine.Ptr->CreateContext();
		asIScriptContext* SecondCtx = SecondEngine.Ptr->CreateContext();
		CHECK((FirstCtx->Prepare(FirstFn)) == (0));
		CHECK((FirstCtx->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(FirstCtx->GetReturnDWord())) == (42));
		CHECK((SecondCtx->Prepare(SecondFn)) == (0));
		CHECK((SecondCtx->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(SecondCtx->GetReturnDWord())) == (42));
		FirstCtx->Release();
		SecondCtx->Release();
		FirstSnap->Release();
		SecondSnap->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMExecutableOwnership.FailedCandidateDoesNotInstallAndExistingBodySurvives", "[VM][VMExecutableOwnership]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Good = MakeReturn42(Function);
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Good, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		asCByteCodeImageBuilder BadBuilder;
		asUINT Slot = 0;
		CHECK((BadBuilder.AddFunctionRequirement(*Function, Slot)) == (asEByteCodeImageStatus::Succeeded));
		uint8 MissingBytes[32] = {};
		MissingBytes[0] = 99;
		asSStableKey Missing;
		asSStableKey::TryCreate(MakeArrayView(MissingBytes, 32), Missing);
		CHECK((BadBuilder.BeginFunction(Missing, Missing, 4, 0)) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Push = ByteImm32(1);
		CHECK((BadBuilder.Emit(asBC_PshC4, MakeArrayView(&Push, 1))) == (asEByteCodeImageStatus::Succeeded));
		asSByteCodeOperand Ret = ByteImm16(0);
		CHECK((BadBuilder.Emit(asBC_RET, MakeArrayView(&Ret, 1))) == (asEByteCodeImageStatus::Succeeded));
		CHECK((BadBuilder.EndFunction()) == (asEByteCodeImageStatus::Succeeded));
		TUniquePtr<asCByteCodeImage> Bad;
		CHECK((BadBuilder.Finish(Bad)) == (asEByteCodeImageStatus::Succeeded));
		asCExecutableSnapshot* Failed = nullptr;
		CHECK((asEByteCodeLinkStatus::Succeeded) != (asLinkByteCodeImage(*Engine.Ptr, *Bad, Failed)));
		CHECK((Failed) == nullptr);
		CHECK((Function->scriptData == nullptr || Function->scriptData->byteCode.GetLength() == 0));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
		Snapshot->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMExecutableOwnership.ExecutionSurvivesProducerRelease", "[VM][VMExecutableOwnership]")
	{
		FNativeEngineOwner Engine;
		asCExecutableSnapshot* Snapshot = nullptr;
		asCScriptFunction* Held = nullptr;
		{
			FDetachedDefinitionFixture Fixture;
			asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
			CHECK(Fixture.FinalizeAndFreeze());
			CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
			TUniquePtr<asCByteCodeImage> Image = MakeReturn42(Function);
			CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
			Held = Snapshot->FindFunction(Function->GetStableKey());
			REQUIRE((Held) != nullptr);
		}
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Held)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
		Snapshot->Release();
	}
}
