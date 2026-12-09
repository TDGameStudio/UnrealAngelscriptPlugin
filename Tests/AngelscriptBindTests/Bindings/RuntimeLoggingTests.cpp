#include "BindTestHarness.h"
#include "Core/AngelscriptEngine.h"
#include "HAL/FileManager.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/OutputDevice.h"
#include "Misc/OutputDeviceRedirector.h"
#include "Misc/ScopeExit.h"
#include "StartAngelscriptHeaders.h"
#include "angelscript.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptRuntimeLoggingTests
{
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

    struct FRuntimeLoggingFixture
    {
        FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/runtime-logging") / Id);
        FAngelscriptEngine Runtime;
        bool Start(const FString& Name, const FString& Source)
        {
            if (!IFileManager::Get().MakeDirectory(*Root, true)
                || !FFileHelper::SaveStringToFile(Source, *(Root / (Name + TEXT(".as"))))) return false;
            FAngelscriptEngineStartupRequest Request{true, true};
            Request.SourceRoots.Add(Root);
            Request.ScriptPackageName = TEXT("/Script/ASRuntimeLogging_") + Id;
            Runtime.Start(Request);
            return Runtime.IsReady();
        }
    };
    struct FScopedAngelscriptModule
    {
        asIScriptModule* Module = nullptr;
        FScopedAngelscriptModule(FAutomationTestBase& Test, FRuntimeLoggingFixture& Fixture,
            const TCHAR* Name, const FString& Source)
        {
            if (Fixture.Start(Name, Source))
                Module = Fixture.Runtime.GetScriptEngine()->GetModule(TCHAR_TO_UTF8(Name));
            else Test.AddInfo(TEXT("Runtime logging startup diagnostic: ") + Fixture.Runtime.GetDiagnostic());

        }
        bool IsValid() const { return Module != nullptr; }
        asIScriptModule& GetModule() const { check(Module); return *Module; }
    };
    bool ExecuteAndExpectInt(FAutomationTestBase& Test, FRuntimeLoggingFixture& Fixture,
        asIScriptModule& Module, const TCHAR* Declaration, const TCHAR* Label, int32 Expected)
    {
        const FString Signature(Declaration);
        if (!Test.TestTrue(TEXT("Logging helper accepts its original no-argument int declaration"),
            Signature.StartsWith(TEXT("int ")) && Signature.EndsWith(TEXT("()")))) return false;
        const FString Name = Signature.Mid(4, Signature.Len() - 6);
        asIScriptFunction* Function = Module.GetFunctionByName(TCHAR_TO_UTF8(*Name));
        if (!Test.TestNotNull(TEXT("Logging global function must exist"), Function)) return false;
        if (!Test.TestEqual(TEXT("Logging function argument count"), Function->GetParamCount(), asUINT(0))
            || !Test.TestEqual(TEXT("Logging function return type"), Function->GetReturnTypeId(), int32(asTYPEID_INT32))) return false;
        FAngelscriptEngine* Backend = FAngelscriptEngine::TryGetByScriptEngine(Fixture.Runtime.GetScriptEngine());
        if (!Test.TestNotNull(TEXT("Logging invocation requires its receiving Runtime context"), Backend)) return false;
        FAngelscriptEngineScope Scope(*Backend);
        asIScriptContext* Context = Fixture.Runtime.GetScriptEngine()->CreateContext();
        if (!Test.TestNotNull(TEXT("Logging invocation requires a script context"), Context)) return false;
        ON_SCOPE_EXIT { Context->Release(); };
        if (!Test.TestEqual(TEXT("Logging function preparation"), Context->Prepare(Function), int32(asSUCCESS))) return false;
        if (!Test.TestEqual(TEXT("Logging function execution"), Context->Execute(), int32(asEXECUTION_FINISHED))) return false;
        return Test.TestEqual(Label, int32(Context->GetReturnDWord()), Expected);
    }
}
#define ASTEST_AS(Source) AngelscriptRuntimeLoggingTests::NormalizeInlineASSource(TEXT(Source))
using namespace AngelscriptRuntimeLoggingTests;

// Original scripts, assertions and output capture helpers are retained from
// Legacy/Coverage/AngelscriptCoverageLoggingTests.cpp. Only startup and call
// transport use the replacement Runtime and its actual disk source pipeline.
struct FBindFixture_RuntimeLoggingTests_Logging_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
private:
	struct FCapturedLogLine
	{
		FString Text;
		ELogVerbosity::Type Verbosity = ELogVerbosity::NoLogging;
		FName Category;
	};

	struct FCapturedLogDevice : FOutputDevice
	{
		TArray<FCapturedLogLine> Lines;

		void Serialize(const TCHAR* Data, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			Lines.Add({ FString(Data), Verbosity, Category });
		}

		bool Contains(const FString& Text, ELogVerbosity::Type Verbosity, const FName& Category) const
		{
			for (const FCapturedLogLine& Line : Lines)
			{
				if (Line.Verbosity == Verbosity
					&& Line.Category == Category
					&& Line.Text.Contains(Text))
				{
					return true;
				}
			}

			return false;
		}

		bool ContainsText(const FString& Text) const
		{
			for (const FCapturedLogLine& Line : Lines)
			{
				if (Line.Text.Contains(Text))
				{
					return true;
				}
			}

			return false;
		}

		bool ContainsTextInCategory(const FString& Text, const FName& Category) const
		{
			for (const FCapturedLogLine& Line : Lines)
			{
				if (Line.Category == Category
					&& Line.Text.Contains(Text))
				{
					return true;
				}
			}

			return false;
		}

		int32 CountText(const FString& Text) const
		{
			int32 Count = 0;
			for (const FCapturedLogLine& Line : Lines)
			{
				if (Line.Text.Contains(Text))
				{
					++Count;
				}
			}

			return Count;
		}
	};

	static void RegisterExpectedLogErrors(FAutomationTestBase& Test)
	{
		Test.AddExpectedError(TEXT("CoverageLogLevel_Error"), EAutomationExpectedErrorFlags::Contains, 1);
		Test.AddExpectedError(TEXT("CoverageCategory_Error"), EAutomationExpectedErrorFlags::Contains, 1);
	}

public:
	void LogVerbosityFunctionsEmitExpectedCategories()
	{
		RegisterExpectedLogErrors(*TestRunner);

		FRuntimeLoggingFixture Engine;

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASCoverageLogging_LogVerbosityFunctions"), ASTEST_AS(R"AS(
			int EmitLogVerbosityMessages()
			{
				UE_LOG(LogAngelscript, Log, "CoverageLogLevel_Log");
				UE_LOGFMT(LogAngelscript, Log, "CoverageLogLevel_Info");
				UE_LOG(LogAngelscript, Display, "CoverageLogLevel_Display");
				UE_LOG(LogAngelscript, Warning, "CoverageLogLevel_Warning");
				UE_LOG(LogAngelscript, Error, "CoverageLogLevel_Error");

				UE_LOG(CoverageCustomCategory, Log, "CoverageCategory_Log");
				UE_LOG(CoverageCustomCategory, Warning, "CoverageCategory_Warning");
				UE_LOG(CoverageCustomCategory, Error, "CoverageCategory_Error");

				return 1;
			}
			)AS"));
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("log verbosity module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		FCapturedLogDevice LogCapture;
		GLog->AddOutputDevice(&LogCapture);
		ON_SCOPE_EXIT
		{
			GLog->RemoveOutputDevice(&LogCapture);
		};

		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, Module.GetModule(), TEXT("int EmitLogVerbosityMessages()"),
			TEXT("AS logging functions should execute"), 1)));
		GLog->FlushThreadedLogs();

		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageLogLevel_Log"), ELogVerbosity::Log, FName(TEXT("LogAngelscript"))),
			TEXT("UE_LOG Log should emit Log verbosity in the LogAngelscript category")));
		ASSERT_THAT(IsTrue(LogCapture.ContainsText(TEXT("CoverageLogLevel_Info")),
			TEXT("UE_LOGFMT should emit its message")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageLogLevel_Display"), ELogVerbosity::Display, FName(TEXT("LogAngelscript"))),
			TEXT("UE_LOG Display should emit Display verbosity in the LogAngelscript category")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageLogLevel_Warning"), ELogVerbosity::Warning, FName(TEXT("LogAngelscript"))),
			TEXT("UE_LOG Warning should emit Warning verbosity in the LogAngelscript category")));
		ASSERT_THAT(IsTrue(LogCapture.ContainsTextInCategory(TEXT("CoverageLogLevel_Error"), FName(TEXT("LogAngelscript"))),
			TEXT("UE_LOG Error should emit its message in the LogAngelscript category")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageCategory_Log"), ELogVerbosity::Log, FName(TEXT("CoverageCustomCategory"))),
			TEXT("custom category UE_LOG Log should preserve category and Log verbosity")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageCategory_Warning"), ELogVerbosity::Warning, FName(TEXT("CoverageCustomCategory"))),
			TEXT("custom category UE_LOG Warning should preserve category and Warning verbosity")));
		ASSERT_THAT(IsTrue(LogCapture.ContainsTextInCategory(TEXT("CoverageCategory_Error"), FName(TEXT("CoverageCustomCategory"))),
			TEXT("custom category UE_LOG Error should preserve category and emit its message")));
		TestRunner->AddInfo(TEXT("Retained logging: LogVerbosityFunctionsEmitExpectedCategories originalAssertions=10 originalScripts=1 actualOutputCaptured=1"));
	}

	void ConditionalLogFunctionsGateOutput()
	{
		TestRunner->AddExpectedError(TEXT("CoverageConditional_Error"), EAutomationExpectedErrorFlags::Contains, 1);
		TestRunner->AddExpectedError(TEXT("CoverageConditional_CategoryErrorTrue"), EAutomationExpectedErrorFlags::Contains, 1);

		FRuntimeLoggingFixture Engine;

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASCoverageLogging_ConditionalLogFunctions"), ASTEST_AS(R"AS(
			int EmitConditionalLogs()
			{
				UE_CLOG(true, LogAngelscript, Log, "CoverageConditional_LogTrue");
				UE_CLOG(false, LogAngelscript, Log, "CoverageConditional_LogFalse");
				UE_CLOGFMT(true, LogAngelscript, Log, "CoverageConditional_InfoTrue");
				UE_CLOGFMT(false, LogAngelscript, Log, "CoverageConditional_InfoFalse");
				UE_CLOG(true, LogAngelscript, Warning, "CoverageConditional_WarningTrue");
				UE_CLOG(false, LogAngelscript, Warning, "CoverageConditional_WarningFalse");
				UE_CLOG(true, LogAngelscript, Error, "CoverageConditional_Error");
				UE_CLOG(false, LogAngelscript, Error, "CoverageConditional_ErrorFalse");

				UE_CLOG(true, CoverageConditionalCategory, Log, "CoverageConditional_CategoryLogTrue");
				UE_CLOG(false, CoverageConditionalCategory, Log, "CoverageConditional_CategoryLogFalse");
				UE_CLOGFMT(true, CoverageConditionalCategory, Log, "CoverageConditional_CategoryInfoTrue");
				UE_CLOGFMT(false, CoverageConditionalCategory, Log, "CoverageConditional_CategoryInfoFalse");
				UE_CLOG(true, CoverageConditionalCategory, Display, "CoverageConditional_DisplayTrue");
				UE_CLOG(false, CoverageConditionalCategory, Display, "CoverageConditional_DisplayFalse");
				UE_CLOG(true, CoverageConditionalCategory, Warning, "CoverageConditional_CategoryWarningTrue");
				UE_CLOG(false, CoverageConditionalCategory, Warning, "CoverageConditional_CategoryWarningFalse");
				UE_CLOG(true, CoverageConditionalCategory, Error, "CoverageConditional_CategoryErrorTrue");
				UE_CLOG(false, CoverageConditionalCategory, Error, "CoverageConditional_CategoryErrorFalse");

				return 1;
			}
			)AS"));
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("conditional log module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		FCapturedLogDevice LogCapture;
		GLog->AddOutputDevice(&LogCapture);
		ON_SCOPE_EXIT
		{
			GLog->RemoveOutputDevice(&LogCapture);
		};

		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, Module.GetModule(), TEXT("int EmitConditionalLogs()"),
			TEXT("conditional logging functions should execute"), 1)));
		GLog->FlushThreadedLogs();

		ASSERT_THAT(IsTrue(LogCapture.ContainsText(TEXT("CoverageConditional_LogTrue")),
			TEXT("UE_CLOG(true) should emit")));
		ASSERT_THAT(IsFalse(LogCapture.ContainsText(TEXT("CoverageConditional_LogFalse")),
			TEXT("UE_CLOG(false) should not emit")));
		ASSERT_THAT(IsTrue(LogCapture.ContainsText(TEXT("CoverageConditional_InfoTrue")),
			TEXT("UE_CLOGFMT(true) should emit")));
		ASSERT_THAT(IsFalse(LogCapture.ContainsText(TEXT("CoverageConditional_InfoFalse")),
			TEXT("UE_CLOGFMT(false) should not emit")));
		ASSERT_THAT(IsTrue(LogCapture.ContainsText(TEXT("CoverageConditional_WarningTrue")),
			TEXT("UE_CLOG Warning(true) should emit")));
		ASSERT_THAT(IsFalse(LogCapture.ContainsText(TEXT("CoverageConditional_WarningFalse")),
			TEXT("UE_CLOG Warning(false) should not emit")));
		ASSERT_THAT(IsTrue(LogCapture.ContainsText(TEXT("CoverageConditional_Error")),
			TEXT("UE_CLOG Error(true) should emit")));
		ASSERT_THAT(IsFalse(LogCapture.ContainsText(TEXT("CoverageConditional_ErrorFalse")),
			TEXT("UE_CLOG Error(false) should not emit")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageConditional_CategoryLogTrue"), ELogVerbosity::Log, FName(TEXT("CoverageConditionalCategory"))),
			TEXT("UE_CLOG(true, category, Log) should preserve category and Log verbosity")));
		ASSERT_THAT(IsFalse(LogCapture.ContainsText(TEXT("CoverageConditional_CategoryLogFalse")),
			TEXT("UE_CLOG(false, category, Log) should not emit")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageConditional_CategoryInfoTrue"), ELogVerbosity::Log, FName(TEXT("CoverageConditionalCategory"))),
			TEXT("UE_CLOGFMT(true, category, Log) should preserve category and Log verbosity")));
		ASSERT_THAT(IsFalse(LogCapture.ContainsText(TEXT("CoverageConditional_CategoryInfoFalse")),
			TEXT("UE_CLOGFMT(false, category, Log) should not emit")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageConditional_DisplayTrue"), ELogVerbosity::Display, FName(TEXT("CoverageConditionalCategory"))),
			TEXT("UE_CLOG(true, category, Display) should preserve category and Display verbosity")));
		ASSERT_THAT(IsFalse(LogCapture.ContainsText(TEXT("CoverageConditional_DisplayFalse")),
			TEXT("UE_CLOG(false, category, Display) should not emit")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageConditional_CategoryWarningTrue"), ELogVerbosity::Warning, FName(TEXT("CoverageConditionalCategory"))),
			TEXT("UE_CLOG(true, category, Warning) should preserve category and Warning verbosity")));
		ASSERT_THAT(IsFalse(LogCapture.ContainsText(TEXT("CoverageConditional_CategoryWarningFalse")),
			TEXT("UE_CLOG(false, category, Warning) should not emit")));
		ASSERT_THAT(IsTrue(LogCapture.ContainsTextInCategory(TEXT("CoverageConditional_CategoryErrorTrue"), FName(TEXT("CoverageConditionalCategory"))),
			TEXT("UE_CLOG(true, category, Error) should preserve category and emit its message")));
		ASSERT_THAT(IsFalse(LogCapture.ContainsText(TEXT("CoverageConditional_CategoryErrorFalse")),
			TEXT("UE_CLOG(false, category, Error) should not emit")));
		TestRunner->AddInfo(TEXT("Retained logging: ConditionalLogFunctionsGateOutput originalAssertions=20 originalScripts=1 actualOutputCaptured=1"));
	}

	void SupportedLogLevelsMapToAutomationSafeVerbosity()
	{
		RegisterExpectedLogErrors(*TestRunner);

		FRuntimeLoggingFixture Engine;

		FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASCoverageLogging_SupportedLogLevels"), ASTEST_AS(R"AS(
			int EmitSupportedLogLevels()
			{
				UE_LOG(LogAngelscript, Log, "CoverageSeverity_Log");
				UE_LOGFMT(LogAngelscript, Log, "CoverageSeverity_Info");
				UE_LOG(LogAngelscript, Display, "CoverageSeverity_Display");
				UE_LOG(LogAngelscript, Warning, "CoverageSeverity_Warning");
				UE_LOG(LogAngelscript, Error, "CoverageLogLevel_Error");

				UE_LOG(CoverageSeverityCategory, Log, "CoverageSeverity_CategoryLog");
				UE_LOGFMT(CoverageSeverityCategory, Log, "CoverageSeverity_CategoryInfo");
				UE_LOG(CoverageSeverityCategory, Display, "CoverageSeverity_CategoryDisplay");
				UE_LOG(CoverageSeverityCategory, Warning, "CoverageSeverity_CategoryWarning");
				UE_LOG(CoverageCustomCategory, Error, "CoverageCategory_Error");

				return 1;
			}
			)AS"));
		ASSERT_THAT(IsTrue(Module.IsValid(), TEXT("supported log-level module should compile")));
		if (!Module.IsValid())
		{
			return;
		}

		FCapturedLogDevice LogCapture;
		GLog->AddOutputDevice(&LogCapture);
		ON_SCOPE_EXIT
		{
			GLog->RemoveOutputDevice(&LogCapture);
		};

		ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, Module.GetModule(), TEXT("int EmitSupportedLogLevels()"),
			TEXT("supported log-level wrappers should execute"), 1)));
		GLog->FlushThreadedLogs();

		ASSERT_THAT(AreEqual(1, LogCapture.CountText(TEXT("CoverageSeverity_Log")),
			TEXT("UE_LOG Log should emit exactly once")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageSeverity_Info"), ELogVerbosity::Log, FName(TEXT("LogAngelscript"))),
			TEXT("UE_LOGFMT Log should use Log verbosity")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageSeverity_Display"), ELogVerbosity::Display, FName(TEXT("LogAngelscript"))),
			TEXT("UE_LOG Display should use Display verbosity")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageSeverity_Warning"), ELogVerbosity::Warning, FName(TEXT("LogAngelscript"))),
			TEXT("UE_LOG Warning should use Warning verbosity")));
		ASSERT_THAT(IsTrue(LogCapture.ContainsTextInCategory(TEXT("CoverageLogLevel_Error"), FName(TEXT("LogAngelscript"))),
			TEXT("UE_LOG Error should emit its message in the LogAngelscript category")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageSeverity_CategoryLog"), ELogVerbosity::Log, FName(TEXT("CoverageSeverityCategory"))),
			TEXT("category UE_LOG Log should preserve the supplied category")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageSeverity_CategoryInfo"), ELogVerbosity::Log, FName(TEXT("CoverageSeverityCategory"))),
			TEXT("category UE_LOGFMT Log should preserve category and Log verbosity")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageSeverity_CategoryDisplay"), ELogVerbosity::Display, FName(TEXT("CoverageSeverityCategory"))),
			TEXT("category UE_LOG Display should preserve category and Display verbosity")));
		ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("CoverageSeverity_CategoryWarning"), ELogVerbosity::Warning, FName(TEXT("CoverageSeverityCategory"))),
			TEXT("category UE_LOG Warning should preserve category and Warning verbosity")));
		ASSERT_THAT(IsTrue(LogCapture.ContainsTextInCategory(TEXT("CoverageCategory_Error"), FName(TEXT("CoverageCustomCategory"))),
			TEXT("category UE_LOG Error should preserve category and emit its message")));
		TestRunner->AddInfo(TEXT("Retained logging: SupportedLogLevelsMapToAutomationSafeVerbosity originalAssertions=12 originalScripts=1 actualOutputCaptured=1"));
	}

    void ConditionalDisplayLoggingUsesDefaultCategory()
    {
        FRuntimeLoggingFixture Engine;
        FScopedAngelscriptModule Module(*TestRunner, Engine, TEXT("ASRuntimeLoggingDisplayCondition"), TEXT(
            "int EmitDisplayCondition() { UE_CLOG(true, LogAngelscript, Display, \"RuntimeDisplayConditionTrue\");"
            " UE_CLOG(false, LogAngelscript, Display, \"RuntimeDisplayConditionFalse\"); return 42; }"));
        ASSERT_THAT(IsTrue(Module.IsValid(), *Engine.Runtime.GetDiagnostic()));
        if (!Module.IsValid()) return;
        FCapturedLogDevice LogCapture;
        GLog->AddOutputDevice(&LogCapture);
        ON_SCOPE_EXIT { GLog->RemoveOutputDevice(&LogCapture); };
        ASSERT_THAT(IsTrue(ExecuteAndExpectInt(*TestRunner, Engine, Module.GetModule(), TEXT("int EmitDisplayCondition()"),
            TEXT("conditional display logging executes"), 42)));
        GLog->FlushThreadedLogs();
        ASSERT_THAT(AreEqual(1, LogCapture.CountText(TEXT("RuntimeDisplayConditionTrue"))));
        ASSERT_THAT(IsTrue(LogCapture.Contains(TEXT("RuntimeDisplayConditionTrue"), ELogVerbosity::Display, FName(TEXT("LogAngelscript")))));
        ASSERT_THAT(IsFalse(LogCapture.ContainsText(TEXT("RuntimeDisplayConditionFalse"))));
        TestRunner->AddInfo(TEXT("Runtime logging display control: trueExactlyOnce=1 falseSuppressed=1 defaultCategory=1 displayVerbosity=1"));
    }
};

TEST_CASE("AngelscriptBind.Bindings.Logging.LogVerbosityFunctionsEmitExpectedCategories", "[Bindings][Logging]")
{
	FBindFixture_RuntimeLoggingTests_Logging_0 FixtureInstance;
	FixtureInstance.LogVerbosityFunctionsEmitExpectedCategories();
}
TEST_CASE("AngelscriptBind.Bindings.Logging.ConditionalLogFunctionsGateOutput", "[Bindings][Logging]")
{
	FBindFixture_RuntimeLoggingTests_Logging_0 FixtureInstance;
	FixtureInstance.ConditionalLogFunctionsGateOutput();
}
TEST_CASE("AngelscriptBind.Bindings.Logging.SupportedLogLevelsMapToAutomationSafeVerbosity", "[Bindings][Logging]")
{
	FBindFixture_RuntimeLoggingTests_Logging_0 FixtureInstance;
	FixtureInstance.SupportedLogLevelsMapToAutomationSafeVerbosity();
}
TEST_CASE("AngelscriptBind.Bindings.Logging.ConditionalDisplayLoggingUsesDefaultCategory", "[Bindings][Logging]")
{
	FBindFixture_RuntimeLoggingTests_Logging_0 FixtureInstance;
	FixtureInstance.ConditionalDisplayLoggingUsesDefaultCategory();
}

#undef ASTEST_AS
#endif
