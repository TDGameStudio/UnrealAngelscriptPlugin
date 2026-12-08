#include "RuntimePreprocessorTestUtils.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptPreprocessorNamespaceFile
{
using namespace AngelscriptPreprocessorTestUtils;
namespace NamespaceTestHelpers
{
    TUniquePtr<FRuntimeLiteralFixture> CreateEditorEngine(FAutomationTestBase& Test)
    {
        auto Fixture = MakeUnique<FRuntimeLiteralFixture>(Test);
        if (!Fixture->EnsurePreprocessOwner()) return nullptr;
        FAngelscriptEngineScope Scope(*Fixture->PreprocessContext());
        if (!Test.TestTrue(TEXT("New Runtime namespace fixture enables Editor scripts"), FAngelscriptEngine::ShouldUseEditorScriptsForCurrentContext())) return nullptr;
        return Fixture;
    }
}

TEST_CLASS_WITH_FLAGS(PreprocessorNamespaces, "Angelscript.UnitTest.Runtime", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(InvalidDeclarationReportsSyntax)
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		FFixtureFile File(TEXT("Tests/Preprocessor/Namespace/InvalidDeclarationReportsSyntax.as"), TEXT(R"(
namespace Gameplay
UCLASS()
class UBrokenNamespaceCarrier : UObject
{
}

int Entry()
{
    return 7;
}
)"));

		auto Session = RunPreprocessSession(Engine, File);
		const auto& Result = Session.Result;

		AssertPreprocessFailed(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 1);
		ASSERT_THAT(IsTrue(Result.ErrorCount >= 1, TEXT("Invalid namespace declaration should emit at least one error diagnostic")));

		if (Result.Modules.Num() == 1)
		{
			FAngelscriptModuleDesc& Module = Result.Modules[0].Get();
			AssertModuleNotDeclaresClass(*TestRunner, Module, TEXT("UBrokenNamespaceCarrier"));
		}

        TestRunner->AddInfo(TEXT("PreprocessorNamespaceInvalid SinglePassRejected=1 DeclaredClass=0"));
		}
	}

	TEST_METHOD(RestrictUsageInactiveBranchIgnored)
	{
		using namespace PreprocessorTestHelpers;

		TUniquePtr<FRuntimeLiteralFixture> OwnedEngine = NamespaceTestHelpers::CreateEditorEngine(*TestRunner);
		if (!this->Assert.IsNotNull(
				OwnedEngine.Get(),
				TEXT("Should create an editor-configured engine")))
		{
			return;
		}

		FRuntimeLiteralFixture& Engine = *OwnedEngine;
		{
		FAngelscriptEngineScope _AutoEngineScope(*Engine.PreprocessContext());
		ON_SCOPE_EXIT
		{
			const TArray<TSharedRef<FAngelscriptModuleDesc>> _ActiveModules = Engine.GetActiveModules();
			for (const TSharedRef<FAngelscriptModuleDesc>& _Module : _ActiveModules)
			{
				Engine.DiscardModule(*_Module->ModuleName);
			}
		};

		ASSERT_THAT(IsTrue(
			FAngelscriptEngine::ShouldUseEditorScriptsForCurrentContext(),
			TEXT("Should run with EDITOR enabled")));

		FFixtureFile File(
			TEXT("Game/Preprocessor/RestrictUsage/InactiveBranchIgnored.as"), TEXT(R"(
#if !EDITOR
#restrict usage disallow Runtime.*
#endif
int Entry()
{
    return 7;
}
)"));

		auto Result = RunPreprocess(Engine, File);
		LogProcessedCode(Result, TEXT("RestrictUsageInactiveBranch"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertNoDiagnostics(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 1);

		if (Result.Modules.Num() > 0)
		{
			const FAngelscriptModuleDesc& Module = Result.Modules[0].Get();

			if (Module.Code.Num() > 0)
			{
				ASSERT_THAT(IsFalse(
					Module.Code[0].Code.Contains(TEXT("#restrict")),
					TEXT("Should strip raw #restrict text from processed code")));
				ASSERT_THAT(IsFalse(
					Module.Code[0].Code.Contains(TEXT("Runtime.*")),
					TEXT("Should not leak the dead-branch pattern into processed code")));
			}

#if WITH_EDITOR
			ASSERT_THAT(AreEqual(
				0,
				Module.UsageRestrictions.Num(),
				TEXT("Should not record usage restriction metadata for inactive branch")));
#endif
		}

		// Compile and execute to confirm the active branch works end-to-end
		static const FName ModuleName(TEXT("Game.Preprocessor.RestrictUsage.InactiveBranchIgnored"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		Engine.ResetDiagnostics();

		const FString ScriptSource = TEXT(R"(
#if !EDITOR
#restrict usage disallow Runtime.*
#endif
int Entry()
{
    return 7;
}
)");

		FCompileObservation Summary;
		const bool bCompiled = CompileModuleWithSummary(
			&Engine,
			ECompileType::SoftReloadOnly,
			ModuleName,
			File.RelativePath,
			ScriptSource,
			true,
			Summary,
			true);

		ASSERT_THAT(IsTrue(bCompiled, TEXT("Should compile through the preprocessor pipeline")));
		ASSERT_THAT(AreEqual(0, Summary.Diagnostics.Num(), TEXT("Should have no compile diagnostics")));

		int32 EntryResult = 0;
		const bool bExecuted = bCompiled
			&& ExecuteIntFunction(&Engine, File.RelativePath, ModuleName, TEXT("int Entry()"), EntryResult);
		ASSERT_THAT(IsTrue(bExecuted, TEXT("Should execute the compiled Entry function")));
		ASSERT_THAT(AreEqual(7, EntryResult, TEXT("Entry should return the active branch result")));

		}
	}

	TEST_METHOD(RestrictUsageAllowPattern)
	{
		using namespace PreprocessorTestHelpers;

		TUniquePtr<FRuntimeLiteralFixture> OwnedEngine = NamespaceTestHelpers::CreateEditorEngine(*TestRunner);
		if (!this->Assert.IsNotNull(OwnedEngine.Get(), TEXT("Should create editor engine")))
		{
			return;
		}

		FRuntimeLiteralFixture& Engine = *OwnedEngine;
		{
		FAngelscriptEngineScope _AutoEngineScope(*Engine.PreprocessContext());
		ON_SCOPE_EXIT
		{
			const TArray<TSharedRef<FAngelscriptModuleDesc>> _ActiveModules = Engine.GetActiveModules();
			for (const TSharedRef<FAngelscriptModuleDesc>& _Module : _ActiveModules)
			{
				Engine.DiscardModule(*_Module->ModuleName);
			}
		};

		FFixtureFile File(TEXT("Game/Preprocessor/Namespace/RestrictAllow.as"), TEXT(R"(
#restrict usage allow Game.UI.*
#restrict usage disallow Game.Internal.*
int Entry()
{
    return 42;
}
)"));

		auto Result = RunPreprocess(Engine, File);
		LogProcessedCode(Result, TEXT("RestrictUsageAllow"));

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 1);
		AssertNoDiagnostics(*TestRunner, Result);

		FAngelscriptModuleDesc* Module = Result.FindModule(
			TEXT("Game.Preprocessor.Namespace.RestrictAllow"));
		ASSERT_THAT(IsNotNull(Module, TEXT("Should find module")));
        if (!Module) return;

#if WITH_EDITOR
		ASSERT_THAT(AreEqual(2, Module->UsageRestrictions.Num(), TEXT("Should record two usage restrictions")));
        if (Module->UsageRestrictions.Num() != 2) return;
		ASSERT_THAT(IsTrue(Module->UsageRestrictions[0].bIsAllow, TEXT("First restriction should be allow")));
		ASSERT_THAT(AreEqual(FString(TEXT("Game.UI.*")), Module->UsageRestrictions[0].Pattern, TEXT("First pattern should be Game.UI.*")));
		ASSERT_THAT(IsFalse(Module->UsageRestrictions[1].bIsAllow, TEXT("Second restriction should be disallow")));
		ASSERT_THAT(AreEqual(FString(TEXT("Game.Internal.*")), Module->UsageRestrictions[1].Pattern, TEXT("Second pattern should be Game.Internal.*")));
#endif

        TestRunner->AddInfo(TEXT("PreprocessorNamespaceRestrictions Count=2 Allow=Game.UI.* Disallow=Game.Internal.*"));
		}
	}

};
}
#endif
