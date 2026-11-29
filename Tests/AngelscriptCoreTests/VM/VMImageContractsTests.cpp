#include "TestHarness.h"
#include "SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_scriptfunction.h"

namespace AngelscriptCoreTests_VM_VMImageContractsTests
{
TEST_CASE("AngelscriptCore.VM.VMImageContracts.RegistrationWritesFunctionRuntime", "[VM][VMImageContracts]")
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 7; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough());
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		REQUIRE((Function) != nullptr);
		asUINT Before = 0;
		CHECK((Function->GetByteCode(&Before)) == nullptr);
		FNativeEngineOwner Engine;
		CHECK((RegisterCompiledDefinitions(*Engine.Ptr, Builder, true)) == (asERegistrationResult::Succeeded));
		asUINT After = 0;
		REQUIRE((Function->GetByteCode(&After)) != nullptr);
		CHECK(After > 0);
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (0));
		CHECK((Context->Execute()) == (asEXECUTION_FINISHED));
		CHECK((static_cast<int32>(Context->GetReturnDWord())) == (7));
		Context->Release();
	}

	TEST_CASE("AngelscriptCore.VM.VMImageContracts.UnregisteredScriptFunctionHasNoRuntime", "[VM][VMImageContracts]")
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 1; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		CHECK(Builder.RunThrough());
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		REQUIRE((Function) != nullptr);
		FNativeEngineOwner Engine;
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		CHECK((Context->Prepare(Function)) == (asINVALID_ARG));
		Context->Release();
	}
	// Note: DuplicateModuleWithDifferentReturnKeepsPublishedRuntime tests
	// AttachCompileOutputModules / Engine.GetModuleCount() == 1, which relies on
	// AngelscriptRuntime's FAngelscriptDescriptorConsumer and stays in Source/AngelscriptTest/.
}
