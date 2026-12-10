#include "BindTestHarness.h"
#include "Core/AngelscriptBindsInternal.h"
#include "as_definitions.h"
#include "RuntimeBoundValueTestInvokers.h"

#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeMathHostProfileTests_MathHostProfile_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void AuthoredInt32AliasUsesExactScalarMetadata()
	{
		using namespace AngelscriptPreprocessorTestUtils;
		FRuntimeLiteralFixture Runtime(*TestRunner); FCompileObservation Observation;
		const bool bCompiled = Runtime.Compile(FName(TEXT("MathInt32Alias")), TEXT("MathInt32Alias.as"),
			TEXT("int32 Echo(int32 Value) { return Value; }"), Observation);
		ASSERT_THAT(IsTrue(bCompiled));
		if (!bCompiled) return;
		auto* Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule("MathInt32Alias");
		ASSERT_THAT(IsNotNull(Module)); if (!Module) return;
		AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(*TestRunner, *Module, TEXT("int32 Echo(int32)"));
		ASSERT_THAT(IsTrue(Invoke.IsValid()));
		Invoke.AddArg(int32(-1234567));
		ASSERT_THAT(AreEqual(int32(-1234567), Invoke.CallAndReturn<int32>(0)));
	}

	void DetachedFloatWidthComesFromHostDefinitionOptions()
	{
		for (bool bWide : {false, true})
		{
			asSDefinitionOptions Options; Options.Kind = asETypeInfoKind::HostProcess; Options.FloatIsFloat64 = bWide;
			auto Definitions = asCDefinitions::Create(Options);
			ASSERT_THAT(IsNotNull(Definitions.Get()));
			if (!Definitions) return;
			FAngelscriptBindState State;
			FAngelscriptBinds Binds(*Definitions, State);
			ASSERT_THAT(IsTrue(Binds.IsSharedDefinitions()));
			ASSERT_THAT(IsFalse(Binds.IsRecording()));
			ASSERT_THAT(AreEqual(bWide, Binds.IsScriptFloat64ForTarget()));
		}
	}
};

TEST_CASE("AngelscriptBind.Bindings.MathHostProfile.AuthoredInt32AliasUsesExactScalarMetadata", "[Bindings][MathHostProfile]")
{
	FBindFixture_RuntimeMathHostProfileTests_MathHostProfile_0 FixtureInstance;
	FixtureInstance.AuthoredInt32AliasUsesExactScalarMetadata();
}
TEST_CASE("AngelscriptBind.Bindings.MathHostProfile.DetachedFloatWidthComesFromHostDefinitionOptions", "[Bindings][MathHostProfile]")
{
	FBindFixture_RuntimeMathHostProfileTests_MathHostProfile_0 FixtureInstance;
	FixtureInstance.DetachedFloatWidthComesFromHostDefinitionOptions();
}

#endif
