#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeNativeIntVectorContractTests_NativeIntVectorContracts_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
        FScopedAngelscriptModule Module(*TestRunner,TEXT("ASNativeIntVectorContract"),Source);
        ASSERT_THAT(IsTrue(Module.IsValid())); if(!Module.IsValid())return;
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner,Module.GetModule(),TEXT("int Run()"),TEXT("Native integer vector contract"),1)));
    }
    void IntVector2ComponentsCopyAndAssignmentAreIndependent()
    { ExpectRun(TEXT("int Run() { FIntVector2 Original(-3,7); FIntVector2 Copy(Original); FIntVector2 Assigned; Assigned=Copy; Assigned.X=11; return Original.X==-3 && Copy.X==-3 && Assigned.X==11 && Assigned.Y==7 && Copy==Original?1:0; }")); }
    void IntVector4ComponentsCopyAndEqualityPreserveSignedValues()
    { ExpectRun(TEXT("int Run() { FIntVector4 Original(-3,7,-11,19); FIntVector4 Copy(Original); FIntVector4 Assigned; Assigned=Copy; Assigned.W=-23; return Original==Copy && Assigned!=Original && Original.X==-3 && Original.Y==7 && Original.Z==-11 && Original.W==19 && Assigned.W==-23?1:0; }")); }
    void IntVector4CompoundOperatorsPreserveTheActualReceiver()
    { ExpectRun(TEXT("int Run() { FIntVector4 Original(8,-12,16,-20); FIntVector4 Work=Original; Work+=FIntVector4(1,2,3,4); Work-=FIntVector4(1,2,3,4); Work*=3; Work/=3; return Work==Original && -Work==FIntVector4(-8,12,-16,20) && Work+(-Work)==FIntVector4(0)?1:0; }")); }
    void SignedIntegerDivisionUsesNativeTruncationTowardZero()
    { ExpectRun(TEXT("int Run() { FIntVector4 Value(-9,9,-7,7); FIntVector4 Positive=Value/2; FIntVector4 Negative=Value/(-2); return Positive==FIntVector4(-4,4,-3,3) && Negative==FIntVector4(4,-4,3,-3)?1:0; }")); }
    void ReadonlyIndexesReadAllTwoAndFourComponents()
    { ExpectRun(TEXT("int Run() { FIntVector2 Two(-5,7); FIntVector4 Four(11,-13,17,-19); return Two[0]==-5 && Two[1]==7 && Four[0]==11 && Four[1]==-13 && Four[2]==17 && Four[3]==-19?1:0; }")); }
    void NativeArraysReturnsAndInOutArgumentsKeepIntegerLayouts()
    { ExpectRun(TEXT("FIntVector4 Make(int X) { return FIntVector4(X,2,3,4); } void Update(FIntVector4&inout Value) { Value.X+=7; } int Run() { TArray<FIntVector4> Four; Four.Add(Make(-3)); FIntVector4 Changed=Four[0]; Update(Changed); TArray<FIntVector2> Two; Two.Add(FIntVector2(-5,7)); return Four[0].X==-3 && Changed.X==4 && Changed.Y==2 && Changed.Z==3 && Changed.W==4 && Four.Contains(Make(-3)) && Two.Contains(FIntVector2(-5,7))?1:0; }")); }
    void ReadonlyIntegerIndexesRejectElementAssignment()
    {
        for(const TCHAR* Source : {TEXT("void Modify() { FIntVector2 Value; Value[0]=9; }"),TEXT("void Modify() { FIntVector4 Value; Value[3]=9; }")})
        {
            FRuntimeLiteralFixture Runtime(*TestRunner); FCompileObservation Observation;
            const bool Compiled=Runtime.Compile(FName(TEXT("ASIntVectorReadonlyIndex")),TEXT("ASIntVectorReadonlyIndex.as"),Source,Observation);
            ASSERT_THAT(IsFalse(Compiled)); ASSERT_THAT(AreEqual(ECompileResult::Error,Observation.CompileResult));
            ASSERT_THAT(AreEqual(0,Observation.CompiledModuleCount));
            bool Matched=false;
            for(const auto& Diagnostic:Observation.Diagnostics)
                if(Diagnostic.bIsError && (Diagnostic.Message.Contains(TEXT("modifiable")) || Diagnostic.Message.Contains(TEXT("const")) || Diagnostic.Message.Contains(TEXT("assignment"))))Matched=true;
            ASSERT_THAT(IsTrue(Matched));
        }
    }
};

TEST_CASE("AngelscriptBind.Bindings.NativeIntVectorContracts.IntVector2ComponentsCopyAndAssignmentAreIndependent", "[Bindings][NativeIntVectorContracts]")
{
	FBindFixture_RuntimeNativeIntVectorContractTests_NativeIntVectorContracts_0 FixtureInstance;
	FixtureInstance.IntVector2ComponentsCopyAndAssignmentAreIndependent();
}
TEST_CASE("AngelscriptBind.Bindings.NativeIntVectorContracts.IntVector4ComponentsCopyAndEqualityPreserveSignedValues", "[Bindings][NativeIntVectorContracts]")
{
	FBindFixture_RuntimeNativeIntVectorContractTests_NativeIntVectorContracts_0 FixtureInstance;
	FixtureInstance.IntVector4ComponentsCopyAndEqualityPreserveSignedValues();
}
TEST_CASE("AngelscriptBind.Bindings.NativeIntVectorContracts.IntVector4CompoundOperatorsPreserveTheActualReceiver", "[Bindings][NativeIntVectorContracts]")
{
	FBindFixture_RuntimeNativeIntVectorContractTests_NativeIntVectorContracts_0 FixtureInstance;
	FixtureInstance.IntVector4CompoundOperatorsPreserveTheActualReceiver();
}
TEST_CASE("AngelscriptBind.Bindings.NativeIntVectorContracts.SignedIntegerDivisionUsesNativeTruncationTowardZero", "[Bindings][NativeIntVectorContracts]")
{
	FBindFixture_RuntimeNativeIntVectorContractTests_NativeIntVectorContracts_0 FixtureInstance;
	FixtureInstance.SignedIntegerDivisionUsesNativeTruncationTowardZero();
}
TEST_CASE("AngelscriptBind.Bindings.NativeIntVectorContracts.ReadonlyIndexesReadAllTwoAndFourComponents", "[Bindings][NativeIntVectorContracts]")
{
	FBindFixture_RuntimeNativeIntVectorContractTests_NativeIntVectorContracts_0 FixtureInstance;
	FixtureInstance.ReadonlyIndexesReadAllTwoAndFourComponents();
}
TEST_CASE("AngelscriptBind.Bindings.NativeIntVectorContracts.NativeArraysReturnsAndInOutArgumentsKeepIntegerLayouts", "[Bindings][NativeIntVectorContracts]")
{
	FBindFixture_RuntimeNativeIntVectorContractTests_NativeIntVectorContracts_0 FixtureInstance;
	FixtureInstance.NativeArraysReturnsAndInOutArgumentsKeepIntegerLayouts();
}
TEST_CASE("AngelscriptBind.Bindings.NativeIntVectorContracts.ReadonlyIntegerIndexesRejectElementAssignment", "[Bindings][NativeIntVectorContracts]")
{
	FBindFixture_RuntimeNativeIntVectorContractTests_NativeIntVectorContracts_0 FixtureInstance;
	FixtureInstance.ReadonlyIntegerIndexesRejectElementAssignment();
}

#endif
