#include "BindTestHarness.h"
#include "NativeEngine/SourceExecution/NativeSourceExecutionTestSupport.h"
#include "as_scriptfunction.h"

#if WITH_ANGELSCRIPT_TESTS

struct FBindFixture_VMImageContractsTests_VMImageContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
public:
	void RegistrationWritesFunctionRuntime()
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 7; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), DescribeBuilderFailure(Builder)));
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		ASSERT_THAT(IsNotNull(Function));
		asUINT Before = 0;
		ASSERT_THAT(IsNull(Function->GetByteCode(&Before)));
		FNativeEngineOwner Engine;
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, Builder, true)));
		asUINT After = 0;
		ASSERT_THAT(IsNotNull(Function->GetByteCode(&After)));
		ASSERT_THAT(IsTrue(After > 0));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		ASSERT_THAT(AreEqual(0, Context->Prepare(Function)));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(AreEqual(7, static_cast<int32>(Context->GetReturnDWord())));
		Context->Release();
	}

	void UnregisteredScriptFunctionHasNoRuntime()
	{
		FSourceExecutionInput Input(TEXT("int Run() { return 1; }"));
		asCBuilder Builder(Input.Sources, Input.Options);
		ASSERT_THAT(IsTrue(Builder.RunThrough(), DescribeBuilderFailure(Builder)));
		asCScriptFunction* Function = FindSourceFunction(Builder, "Run");
		ASSERT_THAT(IsNotNull(Function));
		FNativeEngineOwner Engine;
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		ASSERT_THAT(AreEqual(asINVALID_ARG, Context->Prepare(Function)));
		Context->Release();
	}

	void DuplicateModuleWithDifferentReturnKeepsPublishedRuntime()
	{
		FSourceExecutionInput IntInput(TEXT("int Read() { return 1; }"));
		asCBuilder IntBuilder(IntInput.Sources, IntInput.Options);
		ASSERT_THAT(IsTrue(IntBuilder.RunThrough(), DescribeBuilderFailure(IntBuilder)));
		asCScriptFunction* Left = FindSourceFunction(IntBuilder, "Read");
		FSourceExecutionInput DoubleInput(TEXT("double Read() { return 1.5; }"));
		asCBuilder DoubleBuilder(DoubleInput.Sources, DoubleInput.Options);
		ASSERT_THAT(IsTrue(DoubleBuilder.RunThrough(), DescribeBuilderFailure(DoubleBuilder)));
		asCScriptFunction* Right = FindSourceFunction(DoubleBuilder, "Read");
		ASSERT_THAT(IsNotNull(Left));
		ASSERT_THAT(IsNotNull(Right));
		ASSERT_THAT(IsTrue(Left != Right));
		ASSERT_THAT(IsTrue(Left->GetStableKey() == Right->GetStableKey(), TEXT("Rebuilding the same authored declaration retains its declaration key")));
		FNativeEngineOwner Engine;
		ASSERT_THAT(AreEqual(asERegistrationResult::Succeeded, RegisterCompiledDefinitions(*Engine.Ptr, IntBuilder, true)));

		ASSERT_THAT(AreEqual(asUINT(1), Engine.Ptr->GetModuleCount()));
		auto* PublishedModule = Engine.Ptr->GetModuleByIndex(0);
		const auto Before = Engine.Ptr->GetRegistrationCounts();
		ASSERT_THAT(IsNotNull(PublishedModule));
		// This overload publishes compile-output modules and validates their names
		// before the inner definition-identity registration layer is reached.
		ASSERT_THAT(AreEqual(asERegistrationResult::NameConflict, RegisterCompiledDefinitions(*Engine.Ptr, DoubleBuilder)));
		ASSERT_THAT(IsTrue(Engine.Ptr->GetModuleByIndex(0) == PublishedModule));
		ASSERT_THAT(IsTrue(Engine.Ptr->GetRegistrationCounts() == Before));
		asIScriptContext* Context = Engine.Ptr->CreateContext();
		ASSERT_THAT(AreEqual(0, Context->Prepare(Left)));
		ASSERT_THAT(AreEqual(asEXECUTION_FINISHED, Context->Execute()));
		ASSERT_THAT(AreEqual(1, static_cast<int32>(Context->GetReturnDWord())));
		Context->Release();
	}
};

TEST_CASE("AngelscriptBind.NativeEngine.VMImageContracts.RegistrationWritesFunctionRuntime", "[NativeEngine][VMImageContracts]")
{
	FBindFixture_VMImageContractsTests_VMImageContracts_0 FixtureInstance;
	FixtureInstance.RegistrationWritesFunctionRuntime();
}
TEST_CASE("AngelscriptBind.NativeEngine.VMImageContracts.UnregisteredScriptFunctionHasNoRuntime", "[NativeEngine][VMImageContracts]")
{
	FBindFixture_VMImageContractsTests_VMImageContracts_0 FixtureInstance;
	FixtureInstance.UnregisteredScriptFunctionHasNoRuntime();
}
TEST_CASE("AngelscriptBind.NativeEngine.VMImageContracts.DuplicateModuleWithDifferentReturnKeepsPublishedRuntime", "[NativeEngine][VMImageContracts]")
{
	FBindFixture_VMImageContractsTests_VMImageContracts_0 FixtureInstance;
	FixtureInstance.DuplicateModuleWithDifferentReturnKeepsPublishedRuntime();
}


#endif
