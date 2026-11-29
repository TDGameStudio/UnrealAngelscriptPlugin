#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "Misc/Guid.h"
#if WITH_ANGELSCRIPT_TESTS
using namespace AngelscriptPreprocessorTestUtils;
namespace AngelscriptGuidTestHelpers
{
	static FString ToScriptUIntLiteral(const uint32 Value)
	{
		return FString::Printf(TEXT("%u"), Value);
	}

	static void ReplaceGuidTokens(FString& Source, const TCHAR* Prefix, const FGuid& Value)
	{
		Source.ReplaceInline(*FString::Printf(TEXT("__%s_A__"), Prefix), *ToScriptUIntLiteral(Value[0]), ESearchCase::CaseSensitive);
		Source.ReplaceInline(*FString::Printf(TEXT("__%s_B__"), Prefix), *ToScriptUIntLiteral(Value[1]), ESearchCase::CaseSensitive);
		Source.ReplaceInline(*FString::Printf(TEXT("__%s_C__"), Prefix), *ToScriptUIntLiteral(Value[2]), ESearchCase::CaseSensitive);
		Source.ReplaceInline(*FString::Printf(TEXT("__%s_D__"), Prefix), *ToScriptUIntLiteral(Value[3]), ESearchCase::CaseSensitive);
	}
}

// ----------------------------------------------------------------------------
// Test class
// ----------------------------------------------------------------------------
struct FBindFixture_RuntimeGuidBindingsCoverageTests_GuidBindingsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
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
	void FormatAndSlots()
	{
		using namespace AngelscriptGuidTestHelpers;

		const FGuid ExplicitGuid(1, 2, 3, 4);
		const FString WithHyphens = ExplicitGuid.ToString(EGuidFormats::DigitsWithHyphens);
		const FString Digits = ExplicitGuid.ToString(EGuidFormats::Digits);

		FString ScriptSource = TEXT(R"AS(
			int Guid_ToStringHyphens()
			{
				const FGuid G(__GUID_A__, __GUID_B__, __GUID_C__, __GUID_D__);
				return (G.ToString(EGuidFormats::DigitsWithHyphens) == "__HYPHENS__") ? 1 : 0;
			}

			int Guid_ToStringDigits()
			{
				const FGuid G(__GUID_A__, __GUID_B__, __GUID_C__, __GUID_D__);
				return (G.ToString(EGuidFormats::Digits) == "__DIGITS__") ? 1 : 0;
			}

			int Guid_SlotAccess()
			{
				const FGuid G(__GUID_A__, __GUID_B__, __GUID_C__, __GUID_D__);
				return (G[0] == __GUID_A__ && G[1] == __GUID_B__ && G[2] == __GUID_C__ && G[3] == __GUID_D__) ? 1 : 0;
			}
			)AS");
		ReplaceGuidTokens(ScriptSource, TEXT("GUID"), ExplicitGuid);
		ScriptSource.ReplaceInline(TEXT("__HYPHENS__"), *WithHyphens, ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__DIGITS__"), *Digits, ESearchCase::CaseSensitive);


		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASGuid_FormatSlots"), ScriptSource);
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Guid_ToStringHyphens()"), TEXT("FGuid ToString DigitsWithHyphens should match native"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Guid_ToStringDigits()"), TEXT("FGuid ToString Digits should match native"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Guid_SlotAccess()"), TEXT("FGuid operator[] should return correct components"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void ParseSuccess()
	{
		using namespace AngelscriptGuidTestHelpers;

		const FGuid ExplicitGuid(1, 2, 3, 4);
		const FGuid SentinelGuid(91, 92, 93, 94);
		const FString WithHyphens = ExplicitGuid.ToString(EGuidFormats::DigitsWithHyphens);
		const FString Digits = ExplicitGuid.ToString(EGuidFormats::Digits);

		FString ScriptSource = TEXT(R"AS(
			int Guid_ParseHyphens()
			{
				FGuid Parsed(__SENTINEL_A__, __SENTINEL_B__, __SENTINEL_C__, __SENTINEL_D__);
				if (!FGuid::Parse("__HYPHENS__", Parsed))
				{
					return 0;
				}
				const FGuid Expected(__GUID_A__, __GUID_B__, __GUID_C__, __GUID_D__);
				return (Parsed == Expected) ? 1 : 0;
			}

			int Guid_ParseDigits()
			{
				FGuid Parsed(__SENTINEL_A__, __SENTINEL_B__, __SENTINEL_C__, __SENTINEL_D__);
				if (!FGuid::Parse("__DIGITS__", Parsed))
				{
					return 0;
				}
				const FGuid Expected(__GUID_A__, __GUID_B__, __GUID_C__, __GUID_D__);
				return (Parsed == Expected) ? 1 : 0;
			}

			int Guid_ParseExactHyphens()
			{
				FGuid Parsed(__SENTINEL_A__, __SENTINEL_B__, __SENTINEL_C__, __SENTINEL_D__);
				if (!FGuid::ParseExact("__HYPHENS__", EGuidFormats::DigitsWithHyphens, Parsed))
				{
					return 0;
				}
				const FGuid Expected(__GUID_A__, __GUID_B__, __GUID_C__, __GUID_D__);
				return (Parsed == Expected) ? 1 : 0;
			}

			int Guid_ParseExactDigits()
			{
				FGuid Parsed(__SENTINEL_A__, __SENTINEL_B__, __SENTINEL_C__, __SENTINEL_D__);
				if (!FGuid::ParseExact("__DIGITS__", EGuidFormats::Digits, Parsed))
				{
					return 0;
				}
				const FGuid Expected(__GUID_A__, __GUID_B__, __GUID_C__, __GUID_D__);
				return (Parsed == Expected) ? 1 : 0;
			}
			)AS");
		ReplaceGuidTokens(ScriptSource, TEXT("GUID"), ExplicitGuid);
		ReplaceGuidTokens(ScriptSource, TEXT("SENTINEL"), SentinelGuid);
		ScriptSource.ReplaceInline(TEXT("__HYPHENS__"), *WithHyphens, ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__DIGITS__"), *Digits, ESearchCase::CaseSensitive);


		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASGuid_ParseOk"), ScriptSource);
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Guid_ParseHyphens()"), TEXT("FGuid::Parse should accept DigitsWithHyphens format"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Guid_ParseDigits()"), TEXT("FGuid::Parse should accept Digits format"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Guid_ParseExactHyphens()"), TEXT("FGuid::ParseExact should accept DigitsWithHyphens"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Guid_ParseExactDigits()"), TEXT("FGuid::ParseExact should accept Digits"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void ParseFailure()
	{
		using namespace AngelscriptGuidTestHelpers;

		const FGuid ExplicitGuid(1, 2, 3, 4);
		const FGuid SentinelGuid(91, 92, 93, 94);
		const FString WithHyphens = ExplicitGuid.ToString(EGuidFormats::DigitsWithHyphens);
		const FString InvalidInput = TEXT("not-a-guid");

		FString ScriptSource = TEXT(R"AS(
			int Guid_ParseExactWrongFormat()
			{
				FGuid Parsed(__SENTINEL_A__, __SENTINEL_B__, __SENTINEL_C__, __SENTINEL_D__);
				const FGuid Sentinel(__SENTINEL_A__, __SENTINEL_B__, __SENTINEL_C__, __SENTINEL_D__);
				if (FGuid::ParseExact("__HYPHENS__", EGuidFormats::Digits, Parsed))
				{
					return 0;
				}
				return (Parsed == Sentinel) ? 1 : 0;
			}

			int Guid_ParseInvalid()
			{
				FGuid Parsed(__SENTINEL_A__, __SENTINEL_B__, __SENTINEL_C__, __SENTINEL_D__);
				const FGuid Sentinel(__SENTINEL_A__, __SENTINEL_B__, __SENTINEL_C__, __SENTINEL_D__);
				if (FGuid::Parse("__INVALID__", Parsed))
				{
					return 0;
				}
				return (Parsed == Sentinel) ? 1 : 0;
			}
			)AS");
		ReplaceGuidTokens(ScriptSource, TEXT("SENTINEL"), SentinelGuid);
		ScriptSource.ReplaceInline(TEXT("__HYPHENS__"), *WithHyphens, ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__INVALID__"), *InvalidInput, ESearchCase::CaseSensitive);


		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASGuid_ParseFail"), ScriptSource);
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Guid_ParseExactWrongFormat()"), TEXT("FGuid::ParseExact should reject wrong format and preserve sentinel"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Guid_ParseInvalid()"), TEXT("FGuid::Parse should reject invalid text and preserve sentinel"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}

	void StringConstructor()
	{
		using namespace AngelscriptGuidTestHelpers;

		const FGuid ExplicitGuid(1, 2, 3, 4);
		const FString WithHyphens = ExplicitGuid.ToString(EGuidFormats::DigitsWithHyphens);
		const FString Digits = ExplicitGuid.ToString(EGuidFormats::Digits);

		FString ScriptSource = TEXT(R"AS(
			int Guid_CtorFromHyphens()
			{
				const FGuid FromStr("__HYPHENS__");
				const FGuid Expected(__GUID_A__, __GUID_B__, __GUID_C__, __GUID_D__);
				return (FromStr == Expected) ? 1 : 0;
			}

			int Guid_CtorFromDigits()
			{
				const FGuid FromStr("__DIGITS__");
				const FGuid Expected(__GUID_A__, __GUID_B__, __GUID_C__, __GUID_D__);
				return (FromStr == Expected) ? 1 : 0;
			}
			)AS");
		ReplaceGuidTokens(ScriptSource, TEXT("GUID"), ExplicitGuid);
		ScriptSource.ReplaceInline(TEXT("__HYPHENS__"), *WithHyphens, ESearchCase::CaseSensitive);
		ScriptSource.ReplaceInline(TEXT("__DIGITS__"), *Digits, ESearchCase::CaseSensitive);


		FScopedAngelscriptModule Mod(*TestRunner, TEXT("ASGuid_StrCtor"), ScriptSource);
		if (!Mod.IsValid()) return;
		auto& M = Mod.GetModule();

		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Guid_CtorFromHyphens()"), TEXT("FGuid string ctor should parse DigitsWithHyphens"), 1),
			TEXT("ExpectGlobalInt should pass")));
		ASSERT_THAT(IsTrue(
			ExpectGlobalInt(*TestRunner, M,  TEXT("int Guid_CtorFromDigits()"), TEXT("FGuid string ctor should parse Digits"), 1),
			TEXT("ExpectGlobalInt should pass")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.GuidBindingsCoverage.FormatAndSlots", "[Bindings][GuidBindingsCoverage]")
{
	FBindFixture_RuntimeGuidBindingsCoverageTests_GuidBindingsCoverage_0 FixtureInstance;
	FixtureInstance.FormatAndSlots();
}
TEST_CASE("AngelscriptBind.Bindings.GuidBindingsCoverage.ParseSuccess", "[Bindings][GuidBindingsCoverage]")
{
	FBindFixture_RuntimeGuidBindingsCoverageTests_GuidBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ParseSuccess();
}
TEST_CASE("AngelscriptBind.Bindings.GuidBindingsCoverage.ParseFailure", "[Bindings][GuidBindingsCoverage]")
{
	FBindFixture_RuntimeGuidBindingsCoverageTests_GuidBindingsCoverage_0 FixtureInstance;
	FixtureInstance.ParseFailure();
}
TEST_CASE("AngelscriptBind.Bindings.GuidBindingsCoverage.StringConstructor", "[Bindings][GuidBindingsCoverage]")
{
	FBindFixture_RuntimeGuidBindingsCoverageTests_GuidBindingsCoverage_0 FixtureInstance;
	FixtureInstance.StringConstructor();
}

#endif
