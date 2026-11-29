#include "TestHarness.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_scriptfunction.h"

namespace AngelscriptCoreTests_VM_VMByteCodeImageTests
{
TEST_CASE("AngelscriptCore.VM.VMByteCodeImage.StableAndRuntimeBytesLiveOnFunction", "[VM][VMByteCodeImage]")
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough());
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		REQUIRE((Function) != nullptr);
		CHECK(Function->GetStableByteCode().Num() > 0);
		CHECK(FunctionStableHasOpcode(*Function, asBC_RET));
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, Builder, true)) == (asERegistrationResult::Succeeded));
		asUINT RuntimeLength = 0;
		const asDWORD* Runtime = Function->GetByteCode(&RuntimeLength);
		REQUIRE((Runtime) != nullptr);
		CHECK(RuntimeLength > 0);
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMByteCodeImage.MissingRuntimeRejectsPrepare", "[VM][VMByteCodeImage]")
	{
		FDetachedDefinitionFixture Fixture;
		asCScriptFunction* Function = Fixture.DefineFunction(
			TEXT("Run"), TEXT(""), asFUNC_SCRIPT, Fixture.Set->Primitive(ttInt), {});
		CHECK(Fixture.FinalizeAndFreeze());
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, MoveTemp(Fixture.Set))) == (asERegistrationResult::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (asNO_FUNCTION));
		Context->Release();
	}
}
