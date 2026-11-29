#include "BindTestHarness.h"
#include "RuntimePreprocessorTestUtils.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/OutputDevice.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#if WITH_ANGELSCRIPT_TESTS
struct FBindFixture_RuntimeSnippetConsoleCoverageTests_SnippetConsoleCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
    struct FRuntimeOwner
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Fixture;
        explicit FRuntimeOwner(FAutomationTestBase& Test):Fixture(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Fixture.Compile(TEXT("ASSnippetConsoleHost"),TEXT("ASSnippetConsoleHost.as"),TEXT("int SnippetHostSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Fixture.CompiledOwner->GetScriptEngine());
        }
    };
	struct FSnippetConsoleOutputDevice : FOutputDevice
	{
		FString Text;

		void Serialize(const TCHAR* Data, ELogVerbosity::Type Verbosity, const FName& Category) override
		{
			Text += Data;
			Text += TEXT("\n");
		}
	};

	void ExecuteFileCommandIsRegistered()
	{
		IConsoleObject* ConsoleObject = IConsoleManager::Get().FindConsoleObject(TEXT("as.Snippet.ExecuteFile"));
		ASSERT_THAT(IsNotNull(ConsoleObject, TEXT("Snippet ExecuteFile command should be registered")));
		if (ConsoleObject != nullptr)
		{
			ASSERT_THAT(IsNotNull(ConsoleObject->AsCommand(), TEXT("Snippet ExecuteFile object should be a command")));
		}
	}
	void ExecuteFileRunsStatementSnippet()
	{
		FRuntimeOwner Runtime(*TestRunner);
		FAngelscriptEngine* Owner=Runtime.Start();
		ASSERT_THAT(IsNotNull(Owner));
		if(!Owner)return;
		FAngelscriptEngine& Engine=*Owner;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		IConsoleObject* ConsoleObject = IConsoleManager::Get().FindConsoleObject(TEXT("as.Snippet.ExecuteFile"));
		IConsoleCommand* Command = ConsoleObject != nullptr ? ConsoleObject->AsCommand() : nullptr;
		ASSERT_THAT(IsNotNull(Command, TEXT("Snippet ExecuteFile command should exist")));

		const FString SnippetPath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("AgentTemp/ue-integration/snippet-console"), FGuid::NewGuid().ToString(EGuidFormats::Digits), TEXT("ExecuteFileRunsStatementSnippet.as"));
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(SnippetPath), true);
		ON_SCOPE_EXIT
		{
			IFileManager::Get().Delete(*SnippetPath, false, true, true);
		};

		ASSERT_THAT(IsTrue(
			FFileHelper::SaveStringToFile(TEXT("int Value = 1 + 1;"), *SnippetPath),
			TEXT("Snippet ExecuteFile test should write source file")));

		FSnippetConsoleOutputDevice Output;
		const bool bExecuted = Command->Execute({ SnippetPath }, nullptr, Output);

		ASSERT_THAT(IsTrue(bExecuted, TEXT("Snippet ExecuteFile command delegate should execute")));
		TestRunner->AddInfo(TEXT("ActualSnippetConsoleOutput: ")+Output.Text);
		ASSERT_THAT(IsTrue(Output.Text.Contains(TEXT("succeeded")), TEXT("Snippet ExecuteFile output should report success")));

		}
	}
	void ExecuteFileReportsReadFailure()
	{
		IConsoleObject* ConsoleObject = IConsoleManager::Get().FindConsoleObject(TEXT("as.Snippet.ExecuteFile"));
		IConsoleCommand* Command = ConsoleObject != nullptr ? ConsoleObject->AsCommand() : nullptr;
		ASSERT_THAT(IsNotNull(Command, TEXT("Snippet ExecuteFile command should exist for read failure")));

		const FString MissingPath = FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("AgentTemp/ue-integration/snippet-console"), FGuid::NewGuid().ToString(EGuidFormats::Digits), TEXT("Missing.as"));

		FSnippetConsoleOutputDevice Output;
		const bool bExecuted = Command->Execute({ MissingPath }, nullptr, Output);

		ASSERT_THAT(IsTrue(bExecuted, TEXT("Snippet ExecuteFile read-failure command delegate should execute")));
		ASSERT_THAT(IsTrue(Output.Text.Contains(TEXT("failed to read")), TEXT("Snippet ExecuteFile output should report read failure")));
	}
};

TEST_CASE("AngelscriptBind.Bindings.SnippetConsoleCoverage.ExecuteFileCommandIsRegistered", "[Bindings][SnippetConsoleCoverage]")
{
	FBindFixture_RuntimeSnippetConsoleCoverageTests_SnippetConsoleCoverage_0 FixtureInstance;
	FixtureInstance.ExecuteFileCommandIsRegistered();
}
TEST_CASE("AngelscriptBind.Bindings.SnippetConsoleCoverage.ExecuteFileRunsStatementSnippet", "[Bindings][SnippetConsoleCoverage]")
{
	FBindFixture_RuntimeSnippetConsoleCoverageTests_SnippetConsoleCoverage_0 FixtureInstance;
	FixtureInstance.ExecuteFileRunsStatementSnippet();
}
TEST_CASE("AngelscriptBind.Bindings.SnippetConsoleCoverage.ExecuteFileReportsReadFailure", "[Bindings][SnippetConsoleCoverage]")
{
	FBindFixture_RuntimeSnippetConsoleCoverageTests_SnippetConsoleCoverage_0 FixtureInstance;
	FixtureInstance.ExecuteFileReportsReadFailure();
}

#endif
