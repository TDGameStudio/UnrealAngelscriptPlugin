#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeIntVectorBindingsCoverageTests_IntVectorBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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

public:
	void IntPointArithmetic()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASIntVector_IntPoint"), TEXT(R"AS(
			int IntPoint_Construction()
			{
				FIntPoint P(4, 9);
				return (P.X == 4 && P.Y == 9) ? 1 : 0;
			}

			int IntPoint_Indexing()
			{
				FIntPoint P(4, 9);
				return (P[0] == 4 && P[1] == 9) ? 1 : 0;
			}

			int IntPoint_NegateAdd()
			{
				FIntPoint P(4, 9);
				return ((-P + FIntPoint(10, 20)) == FIntPoint(6, 11)) ? 1 : 0;
			}

			int IntPoint_MulDiv()
			{
				FIntPoint P(4, 9);
				return (((P * 2) / 2) == P) ? 1 : 0;
			}

			int IntPoint_GetMax()
			{
				FIntPoint P(4, 9);
				return (P.GetMax() == 9) ? 1 : 0;
			}

			int IntPoint_GetMin()
			{
				FIntPoint P(4, 9);
				return (P.GetMin() == 4) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntPoint_Construction()"), TEXT("FIntPoint construction should set X and Y"), 1), TEXT("FIntPoint construction should set X and Y")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntPoint_Indexing()"), TEXT("FIntPoint operator[] should access X and Y"), 1), TEXT("FIntPoint operator[] should access X and Y")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntPoint_NegateAdd()"), TEXT("FIntPoint negate+add should compute correctly"), 1), TEXT("FIntPoint negate+add should compute correctly")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntPoint_MulDiv()"), TEXT("FIntPoint multiply then divide should roundtrip"), 1), TEXT("FIntPoint multiply then divide should roundtrip")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntPoint_GetMax()"), TEXT("FIntPoint GetMax should return largest component"), 1), TEXT("FIntPoint GetMax should return largest component")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntPoint_GetMin()"), TEXT("FIntPoint GetMin should return smallest component"), 1), TEXT("FIntPoint GetMin should return smallest component")));
	}

	void IntVectorOps()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASIntVector_IntVec"), TEXT(R"AS(
			int IntVec_ZeroIsZero()
			{
				FIntVector V = FIntVector();
				return V.IsZero() ? 1 : 0;
			}

			int IntVec_Construction()
			{
				FIntVector V(1, 2, 3);
				return (!V.IsZero()) ? 1 : 0;
			}

			int IntVec_Indexing()
			{
				FIntVector V(1, 2, 3);
				return (V[2] == 3) ? 1 : 0;
			}

			int IntVec_AddAssign()
			{
				FIntVector V(1, 2, 3);
				V += FIntVector(4, 5, 6);
				return (V == FIntVector(5, 7, 9)) ? 1 : 0;
			}

			int IntVec_SubAssign()
			{
				FIntVector V(5, 7, 9);
				V -= FIntVector(4, 5, 6);
				return (V == FIntVector(1, 2, 3)) ? 1 : 0;
			}

			int IntVec_MulDivAssign()
			{
				FIntVector V(1, 2, 3);
				V *= 3;
				V /= 3;
				return (V == FIntVector(1, 2, 3)) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec_ZeroIsZero()"), TEXT("Default FIntVector should be zero"), 1), TEXT("Default FIntVector should be zero")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec_Construction()"), TEXT("FIntVector(1,2,3) should not be zero"), 1), TEXT("FIntVector(1,2,3) should not be zero")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec_Indexing()"), TEXT("FIntVector operator[] should access Z"), 1), TEXT("FIntVector operator[] should access Z")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec_AddAssign()"), TEXT("FIntVector += should add componentwise"), 1), TEXT("FIntVector += should add componentwise")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec_SubAssign()"), TEXT("FIntVector -= should subtract componentwise"), 1), TEXT("FIntVector -= should subtract componentwise")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec_MulDivAssign()"), TEXT("FIntVector *= then /= should roundtrip"), 1), TEXT("FIntVector *= then /= should roundtrip")));
	}

	void IntVector2Constructors()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASIntVector_IntVec2"), TEXT(R"AS(
			int IntVec2_Uniform()
			{
				FIntVector2 V(7);
				return (V.X == 7 && V.Y == 7) ? 1 : 0;
			}

			int IntVec2_Copy()
			{
				FIntVector2 V(7);
				FIntVector2 C(V);
				return (C == V) ? 1 : 0;
			}

			int IntVec2_Assignment()
			{
				FIntVector2 V(7);
				FIntVector2 A = FIntVector2();
				A = V;
				return (A == V) ? 1 : 0;
			}

			int IntVec2_Indexing()
			{
				FIntVector2 V(7);
				FIntVector2 C(V);
				return (C[1] == 7) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec2_Uniform()"), TEXT("FIntVector2 uniform ctor should set both components"), 1), TEXT("FIntVector2 uniform ctor should set both components")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec2_Copy()"), TEXT("FIntVector2 copy ctor should produce equal vector"), 1), TEXT("FIntVector2 copy ctor should produce equal vector")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec2_Assignment()"), TEXT("FIntVector2 assignment should produce equal vector"), 1), TEXT("FIntVector2 assignment should produce equal vector")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec2_Indexing()"), TEXT("FIntVector2 operator[] should access Y"), 1), TEXT("FIntVector2 operator[] should access Y")));
	}

	void IntVector4Arithmetic()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASIntVector_IntVec4"), TEXT(R"AS(
			int IntVec4_Negate()
			{
				FIntVector4 V(1, 2, 3, 4);
				return ((-V) == FIntVector4(-1, -2, -3, -4)) ? 1 : 0;
			}

			int IntVec4_Add()
			{
				FIntVector4 V(1, 2, 3, 4);
				return ((V + FIntVector4(1, 1, 1, 1)) == FIntVector4(2, 3, 4, 5)) ? 1 : 0;
			}

			int IntVec4_Subtract()
			{
				FIntVector4 V(1, 2, 3, 4);
				return ((V - FIntVector4(1, 1, 1, 1)) == FIntVector4(0, 1, 2, 3)) ? 1 : 0;
			}

			int IntVec4_MulDiv()
			{
				FIntVector4 V(1, 2, 3, 4);
				return (((V * 2) / 2) == V) ? 1 : 0;
			}

			int IntVec4_Indexing()
			{
				FIntVector4 V(1, 2, 3, 4);
				return (V[3] == 4) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec4_Negate()"), TEXT("FIntVector4 negate should flip all components"), 1), TEXT("FIntVector4 negate should flip all components")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec4_Add()"), TEXT("FIntVector4 addition should be componentwise"), 1), TEXT("FIntVector4 addition should be componentwise")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec4_Subtract()"), TEXT("FIntVector4 subtraction should be componentwise"), 1), TEXT("FIntVector4 subtraction should be componentwise")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec4_MulDiv()"), TEXT("FIntVector4 multiply then divide should roundtrip"), 1), TEXT("FIntVector4 multiply then divide should roundtrip")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int IntVec4_Indexing()"), TEXT("FIntVector4 operator[] should access W"), 1), TEXT("FIntVector4 operator[] should access W")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.IntVectorBindingsCoverage.IntPointArithmetic", "[Bindings][IntVectorBindingsCoverage]")
{
	FBindFixture_RuntimeIntVectorBindingsCoverageTests_IntVectorBindingsCoverage_0 FixtureInstance;
	FixtureInstance.IntPointArithmetic();
}
TEST_CASE("AngelscriptBind.Bindings.IntVectorBindingsCoverage.IntVectorOps", "[Bindings][IntVectorBindingsCoverage]")
{
	FBindFixture_RuntimeIntVectorBindingsCoverageTests_IntVectorBindingsCoverage_0 FixtureInstance;
	FixtureInstance.IntVectorOps();
}
TEST_CASE("AngelscriptBind.Bindings.IntVectorBindingsCoverage.IntVector2Constructors", "[Bindings][IntVectorBindingsCoverage]")
{
	FBindFixture_RuntimeIntVectorBindingsCoverageTests_IntVectorBindingsCoverage_0 FixtureInstance;
	FixtureInstance.IntVector2Constructors();
}
TEST_CASE("AngelscriptBind.Bindings.IntVectorBindingsCoverage.IntVector4Arithmetic", "[Bindings][IntVectorBindingsCoverage]")
{
	FBindFixture_RuntimeIntVectorBindingsCoverageTests_IntVectorBindingsCoverage_0 FixtureInstance;
	FixtureInstance.IntVector4Arithmetic();
}

#endif
