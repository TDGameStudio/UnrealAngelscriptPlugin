#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeVector4fContractTests_NativeVector4fContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    class FScopedAngelscriptModule
    {
        FRuntimeLiteralFixture Runtime;
        asIScriptModule* Module = nullptr;
    public:
        FScopedAngelscriptModule(FAutomationTestBase& Test, const TCHAR* Name, const FString& Source) : Runtime(Test)
        {
            FCompileObservation Observation;
            const bool Ready = Runtime.Compile(FName(Name), FString(Name)+TEXT(".as"), Source, Observation);
            if (!Test.TestTrue(TEXT("Original input module should compile"), Ready)) return;
            Module = Runtime.CompiledOwner->GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            Test.TestNotNull(TEXT("Find the published original input module"), Module);
        }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };

    static bool ExecuteAndExpectInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        Test.AddInfo(Label);
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<int32>(INDEX_NONE), Expected);
    }
    struct FExpectedGlobalInt { const TCHAR* Declaration; const TCHAR* Label; int32 Expected; };
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }
    static bool ExpectGlobalInts(FAutomationTestBase& Test, asIScriptModule& Module, TConstArrayView<FExpectedGlobalInt> Cases)
    {
        bool Passed = true;
        for (const auto& Case : Cases) Passed &= ExpectGlobalInt(Test, Module, Case.Declaration, Case.Label, Case.Expected);
        return Passed;
    }
    static bool ExpectGlobalReturnBool(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, bool Expected)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestEqual(Label, Invoke.CallAndReturn<bool>(!Expected), Expected);
    }
    static bool ExpectGlobalIntAtLeast(FAutomationTestBase& Test, asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Minimum)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test, Module, Declaration);
        return Invoke.IsValid() && Test.TestTrue(Label, Invoke.CallAndReturn<int32>(MIN_int32) >= Minimum);
    }
    void ExpectRun(const TCHAR* Source)
    {
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeVector4fContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Native float vector contract"),1)));
    }
    void ComponentsCopyAndAssignmentKeepIndependentFloatStorage()
    { ExpectRun(TEXT("int Run() { FVector4f Original(1.0f,2.0f,3.0f,4.0f); FVector4f Copy(Original); FVector4f Assigned; Assigned=Copy; Assigned.X=5.0f; return Original.X==1.0f && Copy.X==1.0f && Assigned.X==5.0f && Assigned.Y==2.0f && Assigned.Z==3.0f && Assigned.W==4.0f?1:0; }")); }
    void NativeArithmeticAndCompoundScalePreserveAllComponents()
    { ExpectRun(TEXT("int Run() { FVector4f Value(1.0f,2.0f,3.0f,4.0f); FVector4f Work=(Value+FVector4f(1.0f,1.0f,1.0f,1.0f))-FVector4f(1.0f,1.0f,1.0f,1.0f); float32 Scale=2.0f; Work*=Scale; Work=Work/Scale; return Work==Value && Value*Scale==FVector4f(2.0f,4.0f,6.0f,8.0f)?1:0; }")); }
    void CrossPrecisionConstructorsRoundTripExactlyRepresentableValues()
    { ExpectRun(TEXT("int Run() { FVector4 Original(1.25,2.5,3.75,4.0); FVector4f Single(Original); FVector4 Restored(Single); return Restored==Original && Single.X==1.25f && Single.Y==2.5f && Single.Z==3.75f && Single.W==4.0f?1:0; }")); }
    void ReadonlyIndexerReturnsTheFourNativeFloatComponents()
    { ExpectRun(TEXT("int Run() { FVector4f Value(1.0f,2.0f,3.0f,4.0f); return Value[0]==1.0f && Value[1]==2.0f && Value[2]==3.0f && Value[3]==4.0f?1:0; }")); }
    void ArrayAndFunctionReturnsUseTheFloatVectorNativeLayout()
    { ExpectRun(TEXT("FVector4f Make(float32 X) { return FVector4f(X,2.0f,3.0f,4.0f); } FVector4f Sum(const FVector4f&in A,const FVector4f&in B) { return A+B; } int Run() { TArray<FVector4f> Values; Values.Add(Make(1.25f)); Values.Add(Make(2.5f)); FVector4f Total=Sum(Values[0],Values[1]); return Values.Num()==2 && Values[0].X==1.25f && Total==FVector4f(3.75f,4.0f,6.0f,8.0f)?1:0; }")); }
    void SignedZeroEqualityAndArrayQueriesUseTheNativeOperator()
    { ExpectRun(TEXT("int Run() { FVector4f Positive(0.0f,2.0f,3.0f,4.0f); FVector4f Negative(-0.0f,2.0f,3.0f,4.0f); TArray<FVector4f> Values; Values.Add(Positive); return Positive==Negative && Values.FindIndex(Negative)==0 && Values.Contains(Negative)?1:0; }")); }
    void ReadonlyIndexerRejectsElementAssignment()
    {
        FRuntimeLiteralFixture Runtime(*TestRunner); FCompileObservation Observation;
        const bool Compiled=Runtime.Compile(FName(TEXT("ASVector4fReadonlyIndex")),TEXT("ASVector4fReadonlyIndex.as"),TEXT("void Modify() { FVector4f Value; Value[0]=9.0f; }"),Observation);
        ASSERT_THAT(IsFalse(Compiled)); ASSERT_THAT(AreEqual(ECompileResult::Error,Observation.CompileResult));
        ASSERT_THAT(AreEqual(0,Observation.CompiledModuleCount));
        bool Matched=false;
        for(const auto& Diagnostic:Observation.Diagnostics)
            if(Diagnostic.bIsError && (Diagnostic.Message.Contains(TEXT("modifiable")) || Diagnostic.Message.Contains(TEXT("const")) || Diagnostic.Message.Contains(TEXT("assignment"))))Matched=true;
        ASSERT_THAT(IsTrue(Matched));
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeVector4fContracts.ComponentsCopyAndAssignmentKeepIndependentFloatStorage", "[Bindings][NativeVector4fContracts]")
{
	FBindFixture_RuntimeNativeVector4fContractTests_NativeVector4fContracts_0 FixtureInstance;
	FixtureInstance.ComponentsCopyAndAssignmentKeepIndependentFloatStorage();
}
TEST_CASE("AngelscriptBind.Bindings.NativeVector4fContracts.NativeArithmeticAndCompoundScalePreserveAllComponents", "[Bindings][NativeVector4fContracts]")
{
	FBindFixture_RuntimeNativeVector4fContractTests_NativeVector4fContracts_0 FixtureInstance;
	FixtureInstance.NativeArithmeticAndCompoundScalePreserveAllComponents();
}
TEST_CASE("AngelscriptBind.Bindings.NativeVector4fContracts.CrossPrecisionConstructorsRoundTripExactlyRepresentableValues", "[Bindings][NativeVector4fContracts]")
{
	FBindFixture_RuntimeNativeVector4fContractTests_NativeVector4fContracts_0 FixtureInstance;
	FixtureInstance.CrossPrecisionConstructorsRoundTripExactlyRepresentableValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeVector4fContracts.ReadonlyIndexerReturnsTheFourNativeFloatComponents", "[Bindings][NativeVector4fContracts]")
{
	FBindFixture_RuntimeNativeVector4fContractTests_NativeVector4fContracts_0 FixtureInstance;
	FixtureInstance.ReadonlyIndexerReturnsTheFourNativeFloatComponents();
}
TEST_CASE("AngelscriptBind.Bindings.NativeVector4fContracts.ArrayAndFunctionReturnsUseTheFloatVectorNativeLayout", "[Bindings][NativeVector4fContracts]")
{
	FBindFixture_RuntimeNativeVector4fContractTests_NativeVector4fContracts_0 FixtureInstance;
	FixtureInstance.ArrayAndFunctionReturnsUseTheFloatVectorNativeLayout();
}
TEST_CASE("AngelscriptBind.Bindings.NativeVector4fContracts.SignedZeroEqualityAndArrayQueriesUseTheNativeOperator", "[Bindings][NativeVector4fContracts]")
{
	FBindFixture_RuntimeNativeVector4fContractTests_NativeVector4fContracts_0 FixtureInstance;
	FixtureInstance.SignedZeroEqualityAndArrayQueriesUseTheNativeOperator();
}
TEST_CASE("AngelscriptBind.Bindings.NativeVector4fContracts.ReadonlyIndexerRejectsElementAssignment", "[Bindings][NativeVector4fContracts]")
{
	FBindFixture_RuntimeNativeVector4fContractTests_NativeVector4fContracts_0 FixtureInstance;
	FixtureInstance.ReadonlyIndexerRejectsElementAssignment();
}

#endif
