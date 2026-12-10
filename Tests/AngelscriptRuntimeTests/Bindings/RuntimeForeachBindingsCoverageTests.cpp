#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"

#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
struct FBindFixture_RuntimeForeachBindingsCoverageTests_ForeachBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
    static bool ExpectGlobalReturnFloat(FAutomationTestBase& Test, asIScriptModule& Module,
        const TCHAR* Declaration,const TCHAR* Label,float Expected,float Tolerance=0.01f)
    {
        AngelscriptBoundValueTest::FBoundValueVmInvoker Invoke(Test,Module,Declaration);
        return Invoke.IsValid() && Test.TestTrue(Label,FMath::IsNearlyEqual(
            Invoke.CallAndReturn<double>(double(Expected)+double(Tolerance)+1.0),double(Expected),double(Tolerance)));
    }

	bool VerifyForeachArray(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASForeach_Array"), TEXT(R"AS(
			int ForeachArray_ValueSum()
			{
				TArray<int> Values;
				Values.Add(1);
				Values.Add(2);
				Values.Add(5);
				int Sum = 0;
				for (int Value : Values)
				Sum += Value;
				return Sum;
			}

			int ForeachArray_IndexSum()
			{
				TArray<int> Values;
				Values.Add(1);
				Values.Add(2);
				Values.Add(5);
				int IndexSum = 0;
				int Index = 0;
				for (int Value : Values)
				{
					IndexSum += Index;
					Index += 1;
				}
				return IndexSum;
			}

			int ForeachArray_BreakStops()
			{
				TArray<int> Values;
				Values.Add(1);
				Values.Add(2);
				Values.Add(5);
				Values.Add(99);
				int Sum = 0;
				for (int Value : Values)
				{
					if (Value > 3)
					{
						break;
					}
					Sum += Value;
				}
				return Sum;
			}

			int ForeachArray_ContinueSkips()
			{
				TArray<int> Values;
				Values.Add(1);
				Values.Add(2);
				Values.Add(3);
				Values.Add(4);
				int OddSum = 0;
				for (int Value : Values)
				{
					if ((Value % 2) == 0)
					{
						continue;
					}
					OddSum += Value;
				}
				return OddSum;
			}

			int ForeachArray_FStringConcatLen()
			{
				TArray<FString> Values;
				Values.Add("Hello");
				Values.Add("World");
				int TotalLen = 0;
				for (FString S : Values)
				TotalLen += S.Len();
				return TotalLen;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int ForeachArray_ValueSum()"),         TEXT("TArray foreach value sum should be 8"),                          8 },
			{ TEXT("int ForeachArray_IndexSum()"),         TEXT("TArray foreach index sum should be 3"),                          3 },
			{ TEXT("int ForeachArray_BreakStops()"),       TEXT("TArray foreach break should stop before >3 (sum=1+2=3)"),  3 },
			{ TEXT("int ForeachArray_ContinueSkips()"),    TEXT("TArray foreach continue should skip evens (1+3=4)"),             4 },
			{ TEXT("int ForeachArray_FStringConcatLen()"), TEXT("TArray<FString> foreach length sum should be 10"),              10 },
		};
		return ExpectGlobalInts(Test, Module,  Cases);
	}

	bool VerifyForeachSet(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASForeach_Set"), TEXT(R"AS(
			int ForeachSet_Sum()
			{
				TSet<int> Values;
				Values.Add(2);
				Values.Add(5);
				int Sum = 0;
				for (int Value : Values)
				Sum += Value;
				return Sum;
			}

			int ForeachSet_FStringTotalLen()
			{
				TSet<FString> Values;
				Values.Add("AA");
				Values.Add("BBBB");
				int TotalLen = 0;
				for (FString S : Values)
				TotalLen += S.Len();
				return TotalLen;
			}

			int ForeachSet_NameSawAlpha()
			{
				TSet<FName> Names;
				Names.Add(FName("Alpha"));
				Names.Add(FName("Beta"));
				bool bSawAlpha = false;
				for (FName N : Names)
				{
					if (N == FName("Alpha"))
					{
						bSawAlpha = true;
					}
				}
				return bSawAlpha ? 1 : 0;
			}

			int ForeachSet_NameSawBeta()
			{
				TSet<FName> Names;
				Names.Add(FName("Alpha"));
				Names.Add(FName("Beta"));
				bool bSawBeta = false;
				for (FName N : Names)
				{
					if (N == FName("Beta"))
					{
						bSawBeta = true;
					}
				}
				return bSawBeta ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int ForeachSet_Sum()"),               TEXT("TSet<int> foreach sum should be 7"),                      7 },
			{ TEXT("int ForeachSet_FStringTotalLen()"),   TEXT("TSet<FString> foreach length sum should be 6"),           6 },
			{ TEXT("int ForeachSet_NameSawAlpha()"),      TEXT("TSet<FName> foreach should visit Alpha"),                  1 },
			{ TEXT("int ForeachSet_NameSawBeta()"),       TEXT("TSet<FName> foreach should visit Beta"),                   1 },
		};
		return ExpectGlobalInts(Test, Module,  Cases);
	}

	bool VerifyForeachSetExactVisit(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASForeach_SetExactVisit"), TEXT(R"AS(
			int SetForeach_EmptySkip()
			{
				TSet<int> EmptyValues;
				int Count = 0;
				for (int Value : EmptyValues)
				Count += 1;
				return Count;
			}

			int SetForeach_VisitCount()
			{
				TSet<int> Values;
				Values.Add(2);
				Values.Add(5);
				Values.Add(11);
				int Count = 0;
				for (int Value : Values)
				Count += 1;
				return Count;
			}

			int SetForeach_AllVisited()
			{
				TSet<int> Values;
				Values.Add(2);
				Values.Add(5);
				Values.Add(11);
				TSet<int> Visited;
				for (int Value : Values)
				Visited.Add(Value);
				return (Visited.Num() == 3 && Visited.Contains(2) && Visited.Contains(5) && Visited.Contains(11)) ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int SetForeach_EmptySkip()"),   TEXT("Empty TSet foreach should skip body"),           0 },
			{ TEXT("int SetForeach_VisitCount()"),  TEXT("TSet foreach should visit 3 elements"),          3 },
			{ TEXT("int SetForeach_AllVisited()"),  TEXT("TSet foreach should visit every element"),       1 },
		};
		return ExpectGlobalInts(Test, Module,  Cases);
	}

	bool VerifyForeachMap(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASForeach_Map"), TEXT(R"AS(
			int ForeachMap_ValueSum()
			{
				TMap<FName, int> Values;
				Values.Add(FName("Alpha"), 2);
				Values.Add(FName("Beta"), 5);
				int Sum = 0;
				for (auto& Elem : Values)
				Sum += Elem.Value;
				return Sum;
			}

			int ForeachMap_KeyCount()
			{
				TMap<FName, int> Values;
				Values.Add(FName("Alpha"), 2);
				Values.Add(FName("Beta"), 5);
				int KeyCount = 0;
				for (auto& Elem : Values)
				{
					if (Elem.Key == FName("Alpha") || Elem.Key == FName("Beta"))
					{
						KeyCount += 1;
					}
				}
				return KeyCount;
			}

			int ForeachMap_IntStringValueLen()
			{
				TMap<int, FString> Values;
				Values.Add(1, "AA");
				Values.Add(2, "BBB");
				Values.Add(3, "C");
				int LenSum = 0;
				for (auto& Elem : Values)
				LenSum += Elem.Value.Len();
				return LenSum;
			}

			int ForeachMap_VectorValueXSum()
			{
				TMap<FName, FVector> Values;
				Values.Add(FName("A"), FVector(1, 0, 0));
				Values.Add(FName("B"), FVector(2, 0, 0));
				Values.Add(FName("C"), FVector(3, 0, 0));
				float XSum = 0.0f;
				for (auto& Elem : Values)
				XSum += Elem.Value.X;
				return (XSum > 5.9f && XSum < 6.1f) ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int ForeachMap_ValueSum()"),         TEXT("TMap<FName,int> foreach value sum should be 7"),       7 },
			{ TEXT("int ForeachMap_KeyCount()"),         TEXT("TMap<FName,int> foreach key count should be 2"),       2 },
			{ TEXT("int ForeachMap_IntStringValueLen()"), TEXT("TMap<int,FString> foreach value length sum should be 6"),6 },
			{ TEXT("int ForeachMap_VectorValueXSum()"),   TEXT("TMap<FName,FVector> foreach X sum should be 6"),       1 },
		};
		return ExpectGlobalInts(Test, Module,  Cases);
	}

	bool VerifyForeachMapKeyValue(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASForeach_MapKeyValue"), TEXT(R"AS(
			int MapForeach_EmptySkip()
			{
				TMap<FName, int> Empty;
				int Visits = 0;
				for (auto& Elem : Empty)
				Visits += 1;
				return Visits;
			}

			int MapForeach_AlphaValue()
			{
				TMap<FName, int> Values;
				Values.Add(FName("Alpha"), 2);
				Values.Add(FName("Beta"), 9);
				Values.Add(FName("Gamma"), 17);
				int AlphaValue = -1;
				for (auto& Elem : Values)
				{
					if (Elem.Key == FName("Alpha"))
					{
						AlphaValue = Elem.Value;
					}
				}
				return AlphaValue;
			}

			int MapForeach_BetaValue()
			{
				TMap<FName, int> Values;
				Values.Add(FName("Alpha"), 2);
				Values.Add(FName("Beta"), 9);
				Values.Add(FName("Gamma"), 17);
				int BetaValue = -1;
				for (auto& Elem : Values)
				{
					if (Elem.Key == FName("Beta"))
					{
						BetaValue = Elem.Value;
					}
				}
				return BetaValue;
			}

			int MapForeach_GammaValue()
			{
				TMap<FName, int> Values;
				Values.Add(FName("Alpha"), 2);
				Values.Add(FName("Beta"), 9);
				Values.Add(FName("Gamma"), 17);
				int GammaValue = -1;
				for (auto& Elem : Values)
				{
					if (Elem.Key == FName("Gamma"))
					{
						GammaValue = Elem.Value;
					}
				}
				return GammaValue;
			}

			int MapForeach_VisitCount()
			{
				TMap<FName, int> Values;
				Values.Add(FName("Alpha"), 2);
				Values.Add(FName("Beta"), 9);
				Values.Add(FName("Gamma"), 17);
				int VisitCount = 0;
				for (auto& Elem : Values)
				VisitCount += 1;
				return VisitCount;
			}

			int MapForeach_SeenCount()
			{
				TMap<FName, int> Values;
				Values.Add(FName("Alpha"), 2);
				Values.Add(FName("Beta"), 9);
				Values.Add(FName("Gamma"), 17);
				TMap<FName, int> SeenCounts;
				for (auto& Elem : Values)
				{
					int& Count = SeenCounts.FindOrAdd(Elem.Key);
					Count += 1;
				}
				return SeenCounts.Num();
			}

			int MapForeach_EachSeenOnce()
			{
				TMap<FName, int> Values;
				Values.Add(FName("Alpha"), 2);
				Values.Add(FName("Beta"), 9);
				Values.Add(FName("Gamma"), 17);
				TMap<FName, int> SeenCounts;
				for (auto& Elem : Values)
				{
					int& Count = SeenCounts.FindOrAdd(Elem.Key);
					Count += 1;
				}
				int AlphaCount = 0;
				int BetaCount = 0;
				int GammaCount = 0;
				SeenCounts.Find(FName("Alpha"), AlphaCount);
				SeenCounts.Find(FName("Beta"), BetaCount);
				SeenCounts.Find(FName("Gamma"), GammaCount);
				return (AlphaCount == 1 && BetaCount == 1 && GammaCount == 1) ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int MapForeach_EmptySkip()"),     TEXT("Empty TMap foreach should skip body"),                  0 },
			{ TEXT("int MapForeach_AlphaValue()"),    TEXT("TMap foreach Alpha value should be 2"),                 2 },
			{ TEXT("int MapForeach_BetaValue()"),     TEXT("TMap foreach Beta value should be 9"),                  9 },
			{ TEXT("int MapForeach_GammaValue()"),    TEXT("TMap foreach Gamma value should be 17"),                17 },
			{ TEXT("int MapForeach_VisitCount()"),    TEXT("TMap foreach visit count should be 3"),                 3 },
			{ TEXT("int MapForeach_SeenCount()"),     TEXT("TMap foreach seen count should be 3 keys"),             3 },
			{ TEXT("int MapForeach_EachSeenOnce()"),  TEXT("TMap foreach each key should be seen exactly once"),    1 },
		};
		return ExpectGlobalInts(Test, Module,  Cases);
	}

	bool VerifyForeachNested(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASForeach_Nested"), TEXT(R"AS(
			int ForeachNested_Total()
			{
				TArray<FName> Keys;
				Keys.Add(FName("A"));
				Keys.Add(FName("B"));
				TMap<FName, int> Data;
				Data.Add(FName("A"), 10);
				Data.Add(FName("B"), 20);
				int Total = 0;
				for (FName Key : Keys)
				{
					for (auto& Elem : Data)
					{
						if (Elem.Key == Key)
						{
							Total += Elem.Value;
						}
					}
				}
				return Total;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		return ExpectGlobalInt(Test, Module,
			TEXT("int ForeachNested_Total()"), TEXT("Nested foreach should accumulate 10+20=30"), 30);
	}

	bool VerifyForeachEmpty(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASForeach_Empty"), TEXT(R"AS(
			int ForeachEmpty_Count()
			{
				TArray<int> EmptyArray;
				TSet<int> EmptySet;
				TMap<FName, int> EmptyMap;
				int Count = 0;
				for (int V : EmptyArray)
				Count += 1;
				for (int V : EmptySet)
				Count += 1;
				for (auto& Elem : EmptyMap)
				Count += 1;
				return Count;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		return ExpectGlobalInt(Test, Module,
			TEXT("int ForeachEmpty_Count()"), TEXT("Empty containers should never enter foreach body"), 0);
	}

	bool VerifyForeachUObject(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASForeach_UObject"), TEXT(R"AS(
			int ForeachUObject_Count()
			{
				TArray<UObject> Objects;
				int Count = 0;
				for (UObject Obj : Objects)
				Count += 1;
				return Count;
			}

			int ForeachUObject_NullEntries()
			{
				TArray<UObject> Objects;
				Objects.Add(nullptr);
				Objects.Add(nullptr);
				int Count = 0;
				for (UObject Obj : Objects)
				Count += 1;
				return Count;
			}

			int ForeachFStringArray_LenSum()
			{
				TArray<FString> Strings;
				Strings.Add("AB");
				Strings.Add("CDE");
				Strings.Add("F");
				int LenSum = 0;
				for (FString S : Strings)
				LenSum += S.Len();
				return LenSum;
			}

			int ForeachFNameArray_KnownSentinel()
			{
				TArray<FName> Names;
				Names.Add(FName("Alpha"));
				Names.Add(FName("Beta"));
				int Hits = 0;
				for (FName N : Names)
				{
					if (N == FName("Alpha") || N == FName("Beta"))
					{
						Hits += 1;
					}
				}
				return Hits;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int ForeachUObject_Count()"),         TEXT("Empty UObject array foreach should iterate 0 times"),       0 },
			{ TEXT("int ForeachUObject_NullEntries()"),   TEXT("UObject array with two nulls should iterate twice"),        2 },
			{ TEXT("int ForeachFStringArray_LenSum()"),   TEXT("TArray<FString> foreach length sum should be 6"),           6 },
			{ TEXT("int ForeachFNameArray_KnownSentinel()"),TEXT("TArray<FName> foreach should hit both sentinels"),         2 },
		};
		return ExpectGlobalInts(Test, Module,  Cases);
	}

	bool VerifyForeachConstRef(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASForeach_ConstRef"), TEXT(R"AS(
			int ForeachConstRef_XSum()
			{
				TArray<FVector> Vectors;
				Vectors.Add(FVector(1, 2, 3));
				Vectors.Add(FVector(4, 5, 6));
				float Sum = 0.0f;
				for (FVector V : Vectors)
				Sum += V.X;
				return (Sum > 4.9f && Sum < 5.1f) ? 1 : 0;
			}

			int ForeachConstRef_PreservesOriginal()
			{
				TArray<FVector> Vectors;
				Vectors.Add(FVector(1, 2, 3));
				Vectors.Add(FVector(4, 5, 6));
				float Sum = 0.0f;
				for (FVector V : Vectors)
				Sum += V.X;
				return (Vectors[0].X > 0.9f && Vectors[0].X < 1.1f) ? 1 : 0;
			}

			int ForeachConstRef_BreakPreservesNum()
			{
				TArray<FVector> Vectors;
				Vectors.Add(FVector(1, 2, 3));
				Vectors.Add(FVector(4, 5, 6));
				Vectors.Add(FVector(7, 8, 9));
				for (FVector V : Vectors)
				{
					if (V.X > 3.0f)
					{
						break;
					}
				}
				return Vectors.Num();
			}

			int ForeachConstRef_BreakPreservesLastElement()
			{
				TArray<FVector> Vectors;
				Vectors.Add(FVector(1, 2, 3));
				Vectors.Add(FVector(4, 5, 6));
				Vectors.Add(FVector(7, 8, 9));
				for (FVector V : Vectors)
				{
					if (V.X > 3.0f)
					{
						break;
					}
				}
				float X = Vectors[2].X;
				return (X > 6.9f && X < 7.1f) ? 1 : 0;
			}

			int ForeachConstRef_RotatorYawSum()
			{
				TArray<FRotator> Rots;
				Rots.Add(FRotator(0, 30, 0));
				Rots.Add(FRotator(0, 45, 0));
				Rots.Add(FRotator(0, 25, 0));
				float YawSum = 0.0f;
				for (FRotator R : Rots)
				YawSum += R.Yaw;
				// Sum should be 100 (degrees).
				return (YawSum > 99.9f && YawSum < 100.1f) ? 1 : 0;
			}

			int ForeachConstRef_VectorPartialSumViaContinue()
			{
				TArray<FVector> Vectors;
				Vectors.Add(FVector(1, 0, 0));
				Vectors.Add(FVector(2, 0, 0));
				Vectors.Add(FVector(3, 0, 0));
				float Sum = 0.0f;
				for (FVector V : Vectors)
				{
					if (V.X > 1.5f && V.X < 2.5f)
					{
						continue; // skip X=2
					}
					Sum += V.X;
				}
				return (Sum > 3.9f && Sum < 4.1f) ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		const FExpectedGlobalInt Cases[] = {
			{ TEXT("int ForeachConstRef_XSum()"),                       TEXT("FVector foreach X sum should be ~5"),                       1 },
			{ TEXT("int ForeachConstRef_PreservesOriginal()"),          TEXT("foreach should preserve original array unchanged"),         1 },
			{ TEXT("int ForeachConstRef_BreakPreservesNum()"),          TEXT("break inside foreach should leave array Num=3"),            3 },
			{ TEXT("int ForeachConstRef_BreakPreservesLastElement()"),  TEXT("break inside foreach should leave Vectors[2].X intact (~7)"),1 },
			{ TEXT("int ForeachConstRef_RotatorYawSum()"),              TEXT("FRotator foreach Yaw sum should be ~100"),                  1 },
			{ TEXT("int ForeachConstRef_VectorPartialSumViaContinue()"), TEXT("continue inside foreach should skip middle element (1+3=4)"),1 },
		};
		return ExpectGlobalInts(Test, Module,  Cases);
	}

	bool VerifyForeachReturnType(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASForeach_ReturnType"), TEXT(R"AS(
			// Return bool from foreach-based predicate
			bool ForeachRet_Bool_AnyGreaterThan3()
			{
				TArray<int> Values;
				Values.Add(1);
				Values.Add(2);
				Values.Add(5);
				for (int V : Values)
				{
					if (V > 3)
					{
						return true;
					}
				}
				return false;
			}

			bool ForeachRet_Bool_AllPositive()
			{
				TArray<int> Values;
				Values.Add(1);
				Values.Add(2);
				Values.Add(3);
				for (int V : Values)
				{
					if (V <= 0)
					{
						return false;
					}
				}
				return true;
			}

			// Return float from foreach accumulator
			float ForeachRet_Float_Sum()
			{
				TArray<float> Values;
				Values.Add(1.5f);
				Values.Add(2.5f);
				Values.Add(3.0f);
				float Sum = 0.0f;
				for (float V : Values)
				Sum += V;
				return Sum;
			}

			// Return TArray built via foreach
			TArray<int> ForeachRet_FilteredArray()
			{
				TArray<int> Source;
				Source.Add(1);
				Source.Add(2);
				Source.Add(3);
				Source.Add(4);
				Source.Add(5);
				TArray<int> Evens;
				for (int V : Source)
				{
					if ((V % 2) == 0)
					{
						Evens.Add(V);
					}
				}
				return Evens;
			}

			int ForeachRet_VerifyFilteredArray_Num()
			{
				TArray<int> Evens = ForeachRet_FilteredArray();
				return Evens.Num();
			}

			int ForeachRet_VerifyFilteredArray_First()
			{
				TArray<int> Evens = ForeachRet_FilteredArray();
				return Evens[0];
			}

			int ForeachRet_VerifyFilteredArray_Second()
			{
				TArray<int> Evens = ForeachRet_FilteredArray();
				return Evens[1];
			}

			// Return TMap built via foreach
			TMap<FName, int> ForeachRet_NameLengthMap()
			{
				TArray<FName> Names;
				Names.Add(FName("AB"));
				Names.Add(FName("CDEF"));
				TMap<FName, int> Result;
				for (FName N : Names)
				{
					Result.Add(N, N.ToString().Len());
				}
				return Result;
			}

			int ForeachRet_VerifyMapReturn_Num()
			{
				TMap<FName, int> M = ForeachRet_NameLengthMap();
				return M.Num();
			}

			int ForeachRet_VerifyMapReturn_AB_Len()
			{
				TMap<FName, int> M = ForeachRet_NameLengthMap();
				int Out = 0;
				M.Find(FName("AB"), Out);
				return Out;
			}

			int ForeachRet_VerifyMapReturn_CDEF_Len()
			{
				TMap<FName, int> M = ForeachRet_NameLengthMap();
				int Out = 0;
				M.Find(FName("CDEF"), Out);
				return Out;
			}

			// Return TArray<FVector> built via foreach
			TArray<FVector> ForeachRet_ScaledVectors()
			{
				TArray<FVector> Source;
				Source.Add(FVector(1, 0, 0));
				Source.Add(FVector(0, 2, 0));
				Source.Add(FVector(0, 0, 3));
				TArray<FVector> Result;
				for (FVector V : Source)
				Result.Add(V * 10.0f);
				return Result;
			}

			int ForeachRet_VerifyScaledVectors_Num()
			{
				TArray<FVector> A = ForeachRet_ScaledVectors();
				return A.Num();
			}

			int ForeachRet_VerifyScaledVectors_FirstX()
			{
				TArray<FVector> A = ForeachRet_ScaledVectors();
				return (A[0].X > 9.9f && A[0].X < 10.1f) ? 1 : 0;
			}

			int ForeachRet_VerifyScaledVectors_LastZ()
			{
				TArray<FVector> A = ForeachRet_ScaledVectors();
				return (A[2].Z > 29.9f && A[2].Z < 30.1f) ? 1 : 0;
			}

			// Return TSet<int> built via foreach dedup
			TSet<int> ForeachRet_DedupSet()
			{
				TArray<int> Source;
				Source.Add(1);
				Source.Add(2);
				Source.Add(2);
				Source.Add(3);
				Source.Add(1);
				TSet<int> Result;
				for (int V : Source)
				Result.Add(V);
				return Result;
			}

			int ForeachRet_VerifyDedupSet_Num()
			{
				TSet<int> S = ForeachRet_DedupSet();
				return S.Num();
			}

			int ForeachRet_VerifyDedupSet_ContainsThree()
			{
				TSet<int> S = ForeachRet_DedupSet();
				return S.Contains(3) ? 1 : 0;
			}
			)AS"));
		if (!ModuleScope.IsValid())
		{
			return false;
		}
		asIScriptModule& Module = ModuleScope.GetModule();

		bool bPassed = true;

		// Direct bool returns
		bPassed &= ExpectGlobalReturnBool(Test, Module,
			TEXT("bool ForeachRet_Bool_AnyGreaterThan3()"), TEXT("bool return: any>3 in {1,2,5} should be true"), true);
		bPassed &= ExpectGlobalReturnBool(Test, Module,
			TEXT("bool ForeachRet_Bool_AllPositive()"), TEXT("bool return: all-positive {1,2,3} should be true"), true);

		// Direct float return
		bPassed &= ExpectGlobalReturnFloat(Test, Module,
			TEXT("float ForeachRet_Float_Sum()"), TEXT("float return: sum of {1.5,2.5,3.0} should be 7.0"), 7.0f);

		// Container returns verified via script-side int wrappers
		const FExpectedGlobalInt IntCases[] = {
			{ TEXT("int ForeachRet_VerifyFilteredArray_Num()"),     TEXT("TArray<int> return: filter evens from 1..5 Num=2"),       2 },
			{ TEXT("int ForeachRet_VerifyFilteredArray_First()"),   TEXT("TArray<int> return: first even should be 2"),              2 },
			{ TEXT("int ForeachRet_VerifyFilteredArray_Second()"),  TEXT("TArray<int> return: second even should be 4"),             4 },
			{ TEXT("int ForeachRet_VerifyMapReturn_Num()"),         TEXT("TMap<FName,int> return: Num should be 2"),                 2 },
			{ TEXT("int ForeachRet_VerifyMapReturn_AB_Len()"),      TEXT("TMap<FName,int> return: 'AB' length should be 2"),         2 },
			{ TEXT("int ForeachRet_VerifyMapReturn_CDEF_Len()"),    TEXT("TMap<FName,int> return: 'CDEF' length should be 4"),       4 },
			{ TEXT("int ForeachRet_VerifyScaledVectors_Num()"),     TEXT("TArray<FVector> return: Num should be 3"),                 3 },
			{ TEXT("int ForeachRet_VerifyScaledVectors_FirstX()"),  TEXT("TArray<FVector> return: [0].X should be ~10"),             1 },
			{ TEXT("int ForeachRet_VerifyScaledVectors_LastZ()"),   TEXT("TArray<FVector> return: [2].Z should be ~30"),             1 },
			{ TEXT("int ForeachRet_VerifyDedupSet_Num()"),          TEXT("TSet<int> return from dedup: Num should be 3"),            3 },
			{ TEXT("int ForeachRet_VerifyDedupSet_ContainsThree()"),TEXT("TSet<int> return from dedup: should contain 3"),           1 },
		};
		bPassed &= ExpectGlobalInts(Test, Module,  IntCases);

		return bPassed;
	}

	bool VerifyForeachLogDiagnostic(
		FAutomationTestBase& Test)
	{
		FScopedAngelscriptModule ModuleScope(Test, TEXT("ASForeach_LogDiag"), TEXT(R"AS(
			int ForeachLog_Types()
			{
				// TArray<int>
				TArray<int> Ints;
				Ints.Add(10); Ints.Add(20); Ints.Add(30);
				for (int V : Ints)
				UE_LOGFMT(LogAngelscript, Log, "ForeachLog TArray<int>: {0}", V);

				// TArray<FString>
				TArray<FString> Strs;
				Strs.Add("Hello"); Strs.Add("World");
				for (FString S : Strs)
				UE_LOGFMT(LogAngelscript, Log, "ForeachLog TArray<FString>: {0}", S);

				// TArray<FVector>
				TArray<FVector> Vecs;
				Vecs.Add(FVector(1, 2, 3)); Vecs.Add(FVector(4, 5, 6));
				for (FVector V : Vecs)
				UE_LOGFMT(LogAngelscript, Log, "ForeachLog TArray<FVector>: {0}", V.ToString());

				// TSet<int>
				TSet<int> SInt;
				SInt.Add(7); SInt.Add(8);
				for (int V : SInt)
				UE_LOGFMT(LogAngelscript, Log, "ForeachLog TSet<int>: {0}", V);

				// TMap<FName, int>
				TMap<FName, int> MNameInt;
				MNameInt.Add(FName("A"), 100);
				MNameInt.Add(FName("B"), 200);
				for (auto& Elem : MNameInt)
				UE_LOGFMT(LogAngelscript, Log, "ForeachLog TMap K={0} V={1}", Elem.Key, Elem.Value);

				// TMap<int, FVector>
				TMap<int, FVector> MIntVec;
				MIntVec.Add(1, FVector(10, 20, 30));
				for (auto& Elem : MIntVec)
				UE_LOGFMT(LogAngelscript, Log, "ForeachLog TMap<int,FVector> K={0} V={1}", Elem.Key, Elem.Value.ToString());

				return 1;
			}
			)AS"));
		if (!ModuleScope.IsValid()) return false;
		asIScriptModule& Module = ModuleScope.GetModule();

		return ExpectGlobalInt(Test, Module,
			TEXT("int ForeachLog_Types()"),
			TEXT("Log diagnostic: foreach over various container types should compile and log"), 1);
	}
public:
	void ArrayForeach()
	{
		ASSERT_THAT(IsTrue(
			VerifyForeachArray(*TestRunner),
			TEXT("VerifyForeachArray should pass")));
		ASSERT_THAT(IsTrue(
			VerifyForeachReturnType(*TestRunner),
			TEXT("VerifyForeachReturnType should pass")));
		ASSERT_THAT(IsTrue(
			VerifyForeachLogDiagnostic(*TestRunner),
			TEXT("VerifyForeachLogDiagnostic should pass")));
	}

	void SetForeach()
	{
		ASSERT_THAT(IsTrue(
			VerifyForeachSet(*TestRunner),
			TEXT("VerifyForeachSet should pass")));
	}

	void SetForeachExactVisit()
	{
		ASSERT_THAT(IsTrue(
			VerifyForeachSetExactVisit(*TestRunner),
			TEXT("VerifyForeachSetExactVisit should pass")));
	}

	void MapForeach()
	{
		ASSERT_THAT(IsTrue(
			VerifyForeachMap(*TestRunner),
			TEXT("VerifyForeachMap should pass")));
	}

	void MapForeachKeyValuePairing()
	{
		ASSERT_THAT(IsTrue(
			VerifyForeachMapKeyValue(*TestRunner),
			TEXT("VerifyForeachMapKeyValue should pass")));
	}

	void ForeachNestedArrayMap()
	{
		ASSERT_THAT(IsTrue(
			VerifyForeachNested(*TestRunner),
			TEXT("VerifyForeachNested should pass")));
	}

	void ForeachEmptyContainerSkipsBody()
	{
		ASSERT_THAT(IsTrue(
			VerifyForeachEmpty(*TestRunner),
			TEXT("VerifyForeachEmpty should pass")));
	}

	void ForeachUObjectArrayCompiles()
	{
		ASSERT_THAT(IsTrue(
			VerifyForeachUObject(*TestRunner),
			TEXT("VerifyForeachUObject should pass")));
	}

	void ForeachConstRefPreservesOriginal()
	{
		ASSERT_THAT(IsTrue(
			VerifyForeachConstRef(*TestRunner),
			TEXT("VerifyForeachConstRef should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.ForeachBindingsCoverage.ArrayForeach", "[Bindings][ForeachBindingsCoverage]")
{
	FBindFixture_RuntimeForeachBindingsCoverageTests_ForeachBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ArrayForeach();
}
TEST_CASE("AngelscriptBind.Bindings.ForeachBindingsCoverage.SetForeach", "[Bindings][ForeachBindingsCoverage]")
{
	FBindFixture_RuntimeForeachBindingsCoverageTests_ForeachBindingsCoverage_0 FixtureInstance;
	FixtureInstance.SetForeach();
}
TEST_CASE("AngelscriptBind.Bindings.ForeachBindingsCoverage.SetForeachExactVisit", "[Bindings][ForeachBindingsCoverage]")
{
	FBindFixture_RuntimeForeachBindingsCoverageTests_ForeachBindingsCoverage_0 FixtureInstance;
	FixtureInstance.SetForeachExactVisit();
}
TEST_CASE("AngelscriptBind.Bindings.ForeachBindingsCoverage.MapForeach", "[Bindings][ForeachBindingsCoverage]")
{
	FBindFixture_RuntimeForeachBindingsCoverageTests_ForeachBindingsCoverage_0 FixtureInstance;
	FixtureInstance.MapForeach();
}
TEST_CASE("AngelscriptBind.Bindings.ForeachBindingsCoverage.MapForeachKeyValuePairing", "[Bindings][ForeachBindingsCoverage]")
{
	FBindFixture_RuntimeForeachBindingsCoverageTests_ForeachBindingsCoverage_0 FixtureInstance;
	FixtureInstance.MapForeachKeyValuePairing();
}
TEST_CASE("AngelscriptBind.Bindings.ForeachBindingsCoverage.ForeachNestedArrayMap", "[Bindings][ForeachBindingsCoverage]")
{
	FBindFixture_RuntimeForeachBindingsCoverageTests_ForeachBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ForeachNestedArrayMap();
}
TEST_CASE("AngelscriptBind.Bindings.ForeachBindingsCoverage.ForeachEmptyContainerSkipsBody", "[Bindings][ForeachBindingsCoverage]")
{
	FBindFixture_RuntimeForeachBindingsCoverageTests_ForeachBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ForeachEmptyContainerSkipsBody();
}
TEST_CASE("AngelscriptBind.Bindings.ForeachBindingsCoverage.ForeachUObjectArrayCompiles", "[Bindings][ForeachBindingsCoverage]")
{
	FBindFixture_RuntimeForeachBindingsCoverageTests_ForeachBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ForeachUObjectArrayCompiles();
}
TEST_CASE("AngelscriptBind.Bindings.ForeachBindingsCoverage.ForeachConstRefPreservesOriginal", "[Bindings][ForeachBindingsCoverage]")
{
	FBindFixture_RuntimeForeachBindingsCoverageTests_ForeachBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ForeachConstRefPreservesOriginal();
}

#endif
