#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeEngineBindingsCoverageTests_EngineBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
    static bool ExpectGlobalInt(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    { return ExecuteAndExpectInt(Test, Module, Declaration, Label, Expected); }

public:
	void ValueTypes()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASEngine_ValueTypes"), TEXT(R"AS(
			int ValueTypes_IntDouble()
			{
				int32 Count = 5;
				double Precise = 1.5;
				return (Count == 5 && Precise > 1.49 && Precise < 1.51) ? 1 : 0;
			}

			int ValueTypes_FName()
			{
				FString Text = "Alpha";
				FName Name(Text);
				return (Name == FName("Alpha")) ? 1 : 0;
			}

			int ValueTypes_FVector()
			{
				FVector Vector = FVector(1.0, 2.0, 3.0) + FVector::OneVector;
				return Vector.Equals(FVector(2.0, 3.0, 4.0)) ? 1 : 0;
			}

			int ValueTypes_FRotator()
			{
				FRotator FacingRotation = FVector::RightVector.Rotation();
				return FacingRotation.Equals(FRotator(0.0, 90.0, 0.0), 0.01) ? 1 : 0;
			}

			int ValueTypes_FTransform()
			{
				FTransform Transform = FTransform(FRotator::ZeroRotator, FVector(10.0, 0.0, 0.0), FVector::OneVector);
				FVector Transformed = Transform.TransformPosition(FVector::ForwardVector);
				return Transformed.Equals(FVector(11.0, 0.0, 0.0)) ? 1 : 0;
			}

			int ValueTypes_FText()
			{
				FText Label = FText::FromString("Alpha");
				return (!Label.IsEmpty() && Label.ToString() == "Alpha") ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int ValueTypes_IntDouble()"), TEXT("int32 and double should hold expected values"), 1), TEXT("int32 and double should hold expected values")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int ValueTypes_FName()"), TEXT("FName constructed from FString should match"), 1), TEXT("FName constructed from FString should match")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int ValueTypes_FVector()"), TEXT("FVector addition with OneVector should compute correctly"), 1), TEXT("FVector addition with OneVector should compute correctly")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int ValueTypes_FRotator()"), TEXT("FVector::RightVector.Rotation() should yield (0,90,0)"), 1), TEXT("FVector::RightVector.Rotation() should yield (0,90,0)")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int ValueTypes_FTransform()"), TEXT("FTransform::TransformPosition should offset correctly"), 1), TEXT("FTransform::TransformPosition should offset correctly")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int ValueTypes_FText()"), TEXT("FText::FromString should round-trip correctly"), 1), TEXT("FText::FromString should round-trip correctly")));
	}

	void FNameArrayPaths()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASEngine_FNameArrayCompat"), TEXT(R"AS(
			struct FFNameMemberHolder
			{
				UObject NativeSelf;
				FName Value;
			}

			int FNameArray_AliasAdd()
			{
				FName[] AliasValues;
				AliasValues.Add(FName("Alpha"));
				AliasValues.Add(FName("Gamma"));
				return (AliasValues.Num() == 2 && AliasValues[1] == FName("Gamma")) ? 1 : 0;
			}

			int FNameArray_ExplicitAdd()
			{
				TArray<FName> ExplicitValues;
				ExplicitValues.Add(FName("Beta"));
				FName Copy = FName("Alpha");
				ExplicitValues.Add(Copy);
				return (ExplicitValues.Num() == 2 && ExplicitValues[0] == FName("Beta") && ExplicitValues[1] == FName("Alpha")) ? 1 : 0;
			}

			int FNameArray_Copy()
			{
				FName[] AliasValues;
				AliasValues.Add(FName("Alpha"));
				FName Copy = AliasValues[0];
				return (Copy == FName("Alpha")) ? 1 : 0;
			}

			int FNameArray_MemberHolder()
			{
				FFNameMemberHolder Holder;
				Holder.Value = FName("Delta");
				return (Holder.Value == FName("Delta")) ? 1 : 0;
			}

			int FNameArray_Contains()
			{
				FName[] AliasValues;
				AliasValues.Add(FName("Alpha"));
				TArray<FName> ExplicitValues;
				ExplicitValues.Add(FName("Beta"));
				ExplicitValues.Add(FName("Alpha"));
				return (AliasValues.Contains(FName("Alpha")) && ExplicitValues.Contains(FName("Alpha"))) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int FNameArray_AliasAdd()"), TEXT("FName[] alias should support Add and indexing"), 1), TEXT("FName[] alias should support Add and indexing")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int FNameArray_ExplicitAdd()"), TEXT("TArray<FName> explicit should support Add and copy"), 1), TEXT("TArray<FName> explicit should support Add and copy")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int FNameArray_Copy()"), TEXT("FName copy from array index should preserve value"), 1), TEXT("FName copy from array index should preserve value")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int FNameArray_MemberHolder()"), TEXT("FName struct member should support assignment"), 1), TEXT("FName struct member should support assignment")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int FNameArray_Contains()"), TEXT("FName arrays should support Contains"), 1), TEXT("FName arrays should support Contains")));
	}

	void FNameArrayIndexWriteBack()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASEngine_FNameArrayIdxWB"), TEXT(R"AS(
			int FNameIdxWB_AliasWriteBack()
			{
				FName[] AliasValues;
				AliasValues.Add(FName("Alpha"));
				AliasValues.Add(FName("Beta"));
				FName Copy = AliasValues[0];
				AliasValues[0] = FName("Omega");
				return (Copy == FName("Alpha") && AliasValues[0] == FName("Omega") && AliasValues[1] == FName("Beta")) ? 1 : 0;
			}

			int FNameIdxWB_ExplicitWriteBack()
			{
				TArray<FName> ExplicitValues;
				ExplicitValues.Add(FName("Gamma"));
				ExplicitValues[0] = FName("Sigma");
				return (ExplicitValues[0] == FName("Sigma") && ExplicitValues.Num() == 1) ? 1 : 0;
			}

			int FNameIdxWB_ContainsAfterMutation()
			{
				FName[] AliasValues;
				AliasValues.Add(FName("Alpha"));
				AliasValues[0] = FName("Omega");
				TArray<FName> ExplicitValues;
				ExplicitValues.Add(FName("Gamma"));
				ExplicitValues[0] = FName("Sigma");
				return (AliasValues.Contains(FName("Omega")) && !AliasValues.Contains(FName("Alpha"))
				&& ExplicitValues.Contains(FName("Sigma")) && !ExplicitValues.Contains(FName("Gamma"))) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int FNameIdxWB_AliasWriteBack()"), TEXT("FName[] opIndex write-back should not alias the copy"), 1), TEXT("FName[] opIndex write-back should not alias the copy")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int FNameIdxWB_ExplicitWriteBack()"), TEXT("TArray<FName> opIndex write-back should replace in-place"), 1), TEXT("TArray<FName> opIndex write-back should replace in-place")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int FNameIdxWB_ContainsAfterMutation()"), TEXT("Contains should reflect mutations after opIndex write-back"), 1), TEXT("Contains should reflect mutations after opIndex write-back")));
	}

	void ForeachPaths()
	{

		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASEngine_ForeachCompat"), TEXT(R"AS(
			int Foreach_IntAlias()
			{
				int[] AliasValues;
				AliasValues.Add(1);
				AliasValues.Add(2);
				AliasValues.Add(3);
				int Sum = 0;
				for (int Value : AliasValues)
				{
					Sum += Value;
				}
				return (Sum == 6) ? 1 : 0;
			}

			int Foreach_FNameExplicit()
			{
				TArray<FName> ExplicitNames;
				ExplicitNames.Add(FName("Alpha"));
				ExplicitNames.Add(FName("Beta"));
				int NameCount = 0;
				for (FName Name : ExplicitNames)
				{
					if (Name == FName("Alpha") || Name == FName("Beta"))
					{
						NameCount += 1;
					}
				}
				return (NameCount == 2) ? 1 : 0;
			}

			int Foreach_FVectorExplicit()
			{
				TArray<FVector> ExplicitVectors;
				ExplicitVectors.Add(FVector(1.0, 2.0, 3.0));
				ExplicitVectors.Add(FVector(4.0, 5.0, 6.0));
				double VectorXSum = 0.0;
				for (const FVector& VectorValue : ExplicitVectors)
				{
					VectorXSum += VectorValue.X;
				}
				return (VectorXSum > 4.99 && VectorXSum < 5.01) ? 1 : 0;
			}

			int Foreach_MutatedArray()
			{
				int[] AliasValues;
				AliasValues.Add(1);
				AliasValues.Add(2);
				AliasValues.Add(3);
				AliasValues[1] = 5;
				int MutatedTotal = 0;
				for (int Value : AliasValues)
				{
					MutatedTotal += Value;
				}
				return (MutatedTotal == 9) ? 1 : 0;
			}
			)AS"));
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int Foreach_IntAlias()"), TEXT("range-for over int[] should sum correctly"), 1), TEXT("range-for over int[] should sum correctly")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int Foreach_FNameExplicit()"), TEXT("range-for over TArray<FName> should iterate all elements"), 1), TEXT("range-for over TArray<FName> should iterate all elements")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int Foreach_FVectorExplicit()"), TEXT("range-for over TArray<FVector> const-ref should read X components"), 1), TEXT("range-for over TArray<FVector> const-ref should read X components")));
		ASSERT_THAT(IsTrue(ExpectGlobalInt(*TestRunner, M,  TEXT("int Foreach_MutatedArray()"), TEXT("range-for after opIndex mutation should reflect new values"), 1), TEXT("range-for after opIndex mutation should reflect new values")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.EngineBindingsCoverage.ValueTypes", "[Bindings][EngineBindingsCoverage]")
{
	FBindFixture_RuntimeEngineBindingsCoverageTests_EngineBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ValueTypes();
}
TEST_CASE("AngelscriptBind.Bindings.EngineBindingsCoverage.FNameArrayPaths", "[Bindings][EngineBindingsCoverage]")
{
	FBindFixture_RuntimeEngineBindingsCoverageTests_EngineBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FNameArrayPaths();
}
TEST_CASE("AngelscriptBind.Bindings.EngineBindingsCoverage.FNameArrayIndexWriteBack", "[Bindings][EngineBindingsCoverage]")
{
	FBindFixture_RuntimeEngineBindingsCoverageTests_EngineBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FNameArrayIndexWriteBack();
}
TEST_CASE("AngelscriptBind.Bindings.EngineBindingsCoverage.ForeachPaths", "[Bindings][EngineBindingsCoverage]")
{
	FBindFixture_RuntimeEngineBindingsCoverageTests_EngineBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ForeachPaths();
}

#endif
