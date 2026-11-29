#include "TestHarness.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"

namespace AngelscriptCoreTests_VM_VMScalarTests
{
TEST_CASE("AngelscriptCore.VM.VMScalar.ExecuteConstantReturnFortyTwo", "[VM][VMScalar]")
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 42; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough());
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		REQUIRE((Function) != nullptr);
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, Builder, true)) == (asERegistrationResult::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		REQUIRE((Context) != nullptr);
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMScalar.ExecuteAddSevenAndThirtyFive", "[VM][VMScalar]")
	{
		FSourceExecutionInput Input(TEXT("int Add(int a, int b) { return a + b; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough());
		asCScriptFunction* Function = FindSourceFunction(Builder, "Add");
		REQUIRE((Function) != nullptr);
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, Builder, true)) == (asERegistrationResult::Succeeded));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		REQUIRE((Context) != nullptr);
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->SetArgDWord(0, 7)) == (0));
		CHECK((Context->SetArgDWord(1, 35)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (42));
		Context->Release();
	}
}
