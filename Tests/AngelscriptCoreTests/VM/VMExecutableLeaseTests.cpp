#include "TestHarness.h"
#include "NativeVMTestSupport.h"
#include "as_generic.h"
#include "as_scriptfunction.h"

namespace AngelscriptCoreTests_VM_VMExecutableLeaseTests
{
namespace
{
	int32 GLeaseNativeCalls = 0;

	void LeaseGenericAdd(asIScriptGeneric* Generic)
	{
		const int32 A = static_cast<int32>(Generic->GetArgDWord(0));
		const int32 B = static_cast<int32>(Generic->GetArgDWord(1));
		++GLeaseNativeCalls;
		Generic->SetReturnDWord(static_cast<asDWORD>(A + B));
	}

	asSDefinitionParameter MakeLeaseIntParam(const char* Name)
	{
		asSDefinitionParameter Param;
		Param.Name = Name;
		return Param;
	}

	TUniquePtr<asCByteCodeImage> MakeLeaseReturn42(asCScriptFunction* Function)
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
}



	TEST_CASE("AngelscriptCore.VM.VMExecutableLeases.ExecuteAfterCallerSnapshotReleaseReturnsFortyTwo", "[VM][VMExecutableLeases]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		TUniquePtr<asCByteCodeImage> Image = MakeLeaseReturn42(Function);
		REQUIRE((Image.Get()) != nullptr);
		asCExecutableSnapshot* Snapshot = nullptr;
		CHECK((asLinkByteCodeImage(*Engine.Ptr, *Image, Snapshot)) == (asEByteCodeLinkStatus::Succeeded));
		REQUIRE((Snapshot) != nullptr);
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (0));
		Snapshot->Release();
		Snapshot = nullptr;
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMExecutableLeases.NativePrepareExecuteAddTwentyAndTwentyTwo", "[VM][VMExecutableLeases]")
	{
		GLeaseNativeCalls = 0;
		FDetachedDefinitionFixture Fixture;
		asSDefinitionParameter Params[2] = { MakeLeaseIntParam("a"), MakeLeaseIntParam("b") };
		Params[0].Type = Fixture.Set->Primitive(ttInt);
		Params[1].Type = Fixture.Set->Primitive(ttInt);
		asCScriptFunction* Add = Fixture.DefineFunction(
			TEXT("Add"), TEXT(""), asFUNC_SYSTEM, Fixture.Set->Primitive(ttInt), MakeArrayView(Params, 2));
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		CHECK((Engine.Ptr->BindNativeFunction(Add->GetStableKey(), asFUNCTION(LeaseGenericAdd), asCALL_GENERIC)) == (asEByteCodeLinkStatus::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Add)) == (0));
		CHECK((Context->SetArgDWord(0, 20)) == (0));
		CHECK((Context->SetArgDWord(1, 22)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		CHECK((GLeaseNativeCalls) == (1));
		Context->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMExecutableLeases.MissingPublishedScriptPrepareReturnsNoFunction", "[VM][VMExecutableLeases]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (asNO_FUNCTION));
		Context->Release();
	}
}
