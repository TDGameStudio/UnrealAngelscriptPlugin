#include "BindTestHarness.h"
#include "RuntimeBoundValueTestInvokers.h"

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimeBoundParameterTransportTests_BoundParameterTransport_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	static asIScriptModule* Compile(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime, const TCHAR* Name, const FString& Source)
	{
		FCompileObservation Observation;
		if (!Test.TestTrue(TEXT("Compile parameter transport boundary source"), Runtime.Compile(FName(Name), FString(Name) + TEXT(".as"), Source, Observation))) return nullptr;
		return Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
	}

	void GenericCommaAndElementIdentitySelectExactOverload()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		auto* Module = Compile(*TestRunner, Runtime, TEXT("GenericParameterLookup"), TEXT(R"AS(
			int Select(const TMap<int, FBox>&in Values, int Key) { return Key; }
			int Select(const TMap<int, FPlane>&in Values, int Key) { return Key + 1; }
		)AS"));
		ASSERT_THAT(IsNotNull(Module));
		if (!Module) return;
		auto* Boxes = AngelscriptBoundValueTest::FindOriginalGlobal(*Module, TEXT("int Select(const TMap<int, FBox>&in, int)"));
		auto* Planes = AngelscriptBoundValueTest::FindOriginalGlobal(*Module, TEXT("int Select(const TMap<int, FPlane>&in, int)"));
		ASSERT_THAT(IsNotNull(Boxes));
		ASSERT_THAT(IsNotNull(Planes));
		ASSERT_THAT(IsTrue(Boxes != Planes));
		ASSERT_THAT(IsNull(AngelscriptBoundValueTest::FindOriginalGlobal(*Module, TEXT("int Select(const TMap<uint, FBox>&in, int)"))));
	}

	void ConstNativeInputCannotBecomeWritableReference()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		auto* Module = Compile(*TestRunner, Runtime, TEXT("ConstNativeArgumentBoundary"),
			TEXT("int Mutate(FBox&inout Value) { Value.Min.X = 99.0; return 1; }"));
		ASSERT_THAT(IsNotNull(Module));
		if (!Module) return;
		const FBox Input(FVector(1, 2, 3), FVector(4, 5, 6));
		AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(*TestRunner, *Module, TEXT("int Mutate(FBox&inout)"));
		ASSERT_THAT(IsTrue(Invoke.IsValid()));
		TestRunner->AddExpectedError(TEXT("Match the original SDK argument type and reference mode"), EAutomationExpectedErrorFlags::Contains, 1);
		Invoke.AddArgRef(Input);
		ASSERT_THAT(IsFalse(Invoke.IsValid()));
		ASSERT_THAT(IsTrue(Input.Min.Equals(FVector(1, 2, 3))));
	}

	void Int32ScalarArgumentUsesItsNativeSlot()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		auto* Module = Compile(*TestRunner, Runtime, TEXT("Int32ParameterSlot"), TEXT("int Echo(int Value) { return Value; }"));
		ASSERT_THAT(IsNotNull(Module));
		if (!Module) return;
		AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(*TestRunner, *Module, TEXT("int Echo(int)"));
		ASSERT_THAT(IsTrue(Invoke.IsValid()));
		Invoke.AddArg(int32(-2147483647));
		ASSERT_THAT(AreEqual(int32(-2147483647), Invoke.CallAndReturn<int32>(0)));
	}
};

TEST_CASE("AngelscriptBind.Bindings.BoundParameterTransport.GenericCommaAndElementIdentitySelectExactOverload", "[Bindings][BoundParameterTransport]")
{
	FBindFixture_RuntimeBoundParameterTransportTests_BoundParameterTransport_0 FixtureInstance;
	FixtureInstance.GenericCommaAndElementIdentitySelectExactOverload();
}
TEST_CASE("AngelscriptBind.Bindings.BoundParameterTransport.ConstNativeInputCannotBecomeWritableReference", "[Bindings][BoundParameterTransport]")
{
	FBindFixture_RuntimeBoundParameterTransportTests_BoundParameterTransport_0 FixtureInstance;
	FixtureInstance.ConstNativeInputCannotBecomeWritableReference();
}
TEST_CASE("AngelscriptBind.Bindings.BoundParameterTransport.Int32ScalarArgumentUsesItsNativeSlot", "[Bindings][BoundParameterTransport]")
{
	FBindFixture_RuntimeBoundParameterTransportTests_BoundParameterTransport_0 FixtureInstance;
	FixtureInstance.Int32ScalarArgumentUsesItsNativeSlot();
}

#endif
