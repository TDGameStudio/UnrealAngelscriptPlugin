#include "RuntimePreprocessorTestUtils.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptPreprocessorRangeFile
{
using namespace AngelscriptPreprocessorTestUtils;
	inline bool IsInlineASWhitespace(const TCHAR Character)
	{
		return Character == TEXT(' ') || Character == TEXT('\t') || Character == TEXT('\r');
	}

	inline bool IsInlineASWhitespaceOnlyLine(const FString& Line)
	{
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				return false;
			}
		}

		return true;
	}

	inline int32 CountInlineASIndent(const FString& Line)
	{
		int32 Count = 0;
		for (const TCHAR Character : Line)
		{
			if (!IsInlineASWhitespace(Character))
			{
				break;
			}

			++Count;
		}

		return Count;
	}

	inline FString NormalizeInlineASSource(const TCHAR* Source)
	{
		if (Source == nullptr)
		{
			return FString();
		}

		FString Text(Source);
		Text.ReplaceInline(TEXT("\r\n"), TEXT("\n"));
		Text.ReplaceInline(TEXT("\r"), TEXT("\n"));

		TArray<FString> Lines;
		Text.ParseIntoArrayLines(Lines, false);
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines[0]))
		{
			Lines.RemoveAt(0, 1, EAllowShrinking::No);
		}
		while (Lines.Num() > 0 && IsInlineASWhitespaceOnlyLine(Lines.Last()))
		{
			Lines.Pop(EAllowShrinking::No);
		}

		int32 CommonIndent = MAX_int32;
		for (const FString& Line : Lines)
		{
			if (!IsInlineASWhitespaceOnlyLine(Line))
			{
				CommonIndent = FMath::Min(CommonIndent, CountInlineASIndent(Line));
			}
		}
		if (CommonIndent == MAX_int32)
		{
			CommonIndent = 0;
		}

		FString Result;
		for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
		{
			FString Line = Lines[LineIndex];
			if (!IsInlineASWhitespaceOnlyLine(Line) && CommonIndent > 0)
			{
				Line.RightChopInline(CommonIndent, EAllowShrinking::No);
			}

			if (LineIndex > 0)
			{
				Result += TEXT("\n");
			}
			Result += Line;
		}

		return Result;
	}


struct FBindFixture_RuntimePreprocessorRangeForTests_PreprocessorRangeFor_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void RangeForRewritePreservesUEBehavior()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);

		FFixtureFile File(
			TEXT("Tests/Preprocessor/RangeFor/PreservesUEBehavior.as"),
			NormalizeInlineASSource(TEXT(R"AS(
				void Iterate(TArray<int>& Values, TMap<FString, int>& Lookup)
				{
					FString Preserved = "for (int Fake : Values)";
					// for (int Commented : Values) {}

					for (int Value : Values)
					{
						Print(f"{Value}");
					}

					for (auto Element : Lookup)
					{
						Print(Element.GetKey());
					}

					for (int Index = 0; Index < 1; ++Index)
					{
						Print(f"{Index}");
					}
				}
				)AS")));

		const PreprocessorTestHelpers::FResult Result = RunPreprocess(Engine, File);
		AssertPreprocessSucceeded(*TestRunner, Result);
		const FAngelscriptModuleDesc* Module = AssertModuleExists(
			*TestRunner,
			Result,
			TEXT("Tests.Preprocessor.RangeFor.PreservesUEBehavior"));
		ASSERT_THAT(IsNotNull(Module, TEXT("Range-for fixture should emit its module")));
		if (Module == nullptr)
		{
			return;
		}

		const FString ProcessedCode = Result.JoinedCode(*Module);
		ASSERT_THAT(IsTrue(
			ProcessedCode.Contains(TEXT("Values.Iterator();"))
				&& ProcessedCode.Contains(TEXT("_Iterator.CanProceed;"))
				&& ProcessedCode.Contains(TEXT("_Iterator.Proceed();")),
			TEXT("Array range-for should lower to the UE iterator protocol while preserving source whitespace")));
		ASSERT_THAT(IsTrue(
			ProcessedCode.Contains(TEXT("int __auto_constref_type Value = _Iterator.Proceed();")),
			TEXT("Array range-for should preserve the historical const-ref element marker")));
		ASSERT_THAT(IsTrue(
			ProcessedCode.Contains(TEXT("auto __auto_constref_type Element = _Iterator.Proceed();")),
			TEXT("Map range-for should preserve auto iterator element lowering")));
		ASSERT_THAT(IsTrue(
			ProcessedCode.Contains(TEXT("for (int Index = 0; Index < 1; ++Index)")),
			TEXT("Classic for loops should remain unchanged")));
		ASSERT_THAT(IsTrue(
			ProcessedCode.Contains(TEXT("\"for (int Fake : Values)\"")),
			TEXT("Range-for spelling inside strings should remain unchanged")));
		ASSERT_THAT(IsTrue(
			ProcessedCode.Contains(TEXT("// for (int Commented : Values) {}")),
			TEXT("Range-for spelling inside comments should remain unchanged")));
        TestRunner->AddInfo(TEXT("PreprocessorRangeOriginal ArrayUEProtocol=1 IntConstRefMarker=1 MapAutoMarker=1 ClassicForPreserved=1 StringCommentDecoysPreserved=1"));
	}

    void ArrayAndMapRangeLoopsExecuteThroughRuntime()
    {
        FRuntimeLiteralFixture Fixture(*TestRunner);
        const FString Source = TEXT(R"(
int Entry()
{
    TArray<int> Values;
    Values.Add(1);
    Values.Add(2);
    Values.Add(3);
    TMap<FString, int> Lookup;
    Lookup.Add("A", 10);
    Lookup.Add("B", 20);
    int ArrayTotal = 0;
    for (int Value : Values)
    {
        ArrayTotal += Value;
    }
    int MapTotal = 0;
    int KeyChars = 0;
    for (auto Element : Lookup)
    {
        MapTotal += Element.GetValue();
        KeyChars += Element.GetKey().Len();
    }
    int ClassicTotal = 0;
    for (int Index = 0; Index < 3; ++Index)
    {
        ClassicTotal += Index;
    }
    return ArrayTotal == 6 && MapTotal == 30 && KeyChars == 2 && ClassicTotal == 3 ? 1 : 0;
}
)");
        FCompileObservation Observation;
        if (!TestRunner->TestTrue(TEXT("Real range loops reach Runtime Ready"), Fixture.Compile(FName(TEXT("RuntimeRangeFor")), TEXT("RuntimeRangeFor.as"), Source, Observation))) return;
        int32 Value = 0;
        if (!TestRunner->TestTrue(TEXT("Range loop source actually executes"), ExecuteIntFunction(&Fixture, TEXT("RuntimeRangeFor.as"), FName(TEXT("RuntimeRangeFor")), TEXT("int Entry()"), Value))) return;
        const bool Good = TestRunner->TestEqual(TEXT("Array/map/key/classic iteration checks all succeed"), Value, 1);
        Fixture.StopCompiled();
        if (Good) TestRunner->AddInfo(TEXT("PreprocessorRangeRuntime ArraySum=6 MapSum=30 KeyChars=2 ClassicSum=3 Entry=1 SDKReleased=1"));
    }
};

TEST_CASE("AngelscriptBind.Bindings.PreprocessorRangeFor.RangeForRewritePreservesUEBehavior", "[Bindings][PreprocessorRangeFor]")
{
	FBindFixture_RuntimePreprocessorRangeForTests_PreprocessorRangeFor_0 FixtureInstance;
	FixtureInstance.RangeForRewritePreservesUEBehavior();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorRangeFor.ArrayAndMapRangeLoopsExecuteThroughRuntime", "[Bindings][PreprocessorRangeFor]")
{
	FBindFixture_RuntimePreprocessorRangeForTests_PreprocessorRangeFor_0 FixtureInstance;
	FixtureInstance.ArrayAndMapRangeLoopsExecuteThroughRuntime();
}

}
#endif
