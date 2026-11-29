#include "RuntimePreprocessorTestUtils.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptPreprocessorPathFile
{
using namespace AngelscriptPreprocessorTestUtils;

bool VerifyOriginalWindowsModulesExecute(FRuntimeLiteralFixture& Fixture, const TArray<PreprocessorTestHelpers::FFixtureFile>& Files)
{
    FAutomationTestBase& Test = Fixture.Test;
    const FString DiskRoot = Fixture.Root / TEXT("WindowsModules");
    for (const auto& File : Files)
    {
        const FString Destination = FPaths::ConvertRelativePathToFull(DiskRoot / File.RelativePath);
        FString Source;
        if (!Test.TestTrue(TEXT("Original Windows source remains inside Runtime root"), FPaths::IsUnderDirectory(Destination, DiskRoot))
            || !Test.TestTrue(TEXT("Original Windows fixture can be read"), FFileHelper::LoadFileToString(Source, *File.AbsolutePath))
            || !Test.TestTrue(TEXT("Windows module directory exists"), IFileManager::Get().MakeDirectory(*FPaths::GetPath(Destination), true))
            || !Test.TestTrue(TEXT("Exact Windows fixture reaches Runtime disk root"), FFileHelper::SaveStringToFile(Source, *Destination))) return false;
    }
    Fixture.StopCompiled(); Fixture.CompiledOwner = MakeUnique<FAngelscriptRuntime>();
    FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(DiskRoot);
    Request.ScriptPackageName = TEXT("/Script/ASWindowsModulePaths_") + Fixture.Id;
    Fixture.CompiledOwner->Start(Request);
    if (!Fixture.CompiledOwner->IsReady()) Test.AddInfo(TEXT("PreprocessorWindowsStartupFailure: ") + Fixture.CompiledOwner->GetDiagnostic());
    if (!Test.TestTrue(TEXT("Original Windows modules reach Runtime Ready"), Fixture.CompiledOwner->IsReady())) return false;
    bool Good = Test.TestEqual(TEXT("Both original Windows source files discovered"), Fixture.CompiledOwner->GetDiscoveredSourceCount(), 2);
    Good &= Test.TestEqual(TEXT("Both original Windows modules published"), Fixture.CompiledOwner->GetPublishedModuleCount(), 2);
    asIScriptEngine* SDK = Fixture.CompiledOwner->GetScriptEngine();
    auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(SDK);
    if (!Test.TestNotNull(TEXT("Windows module Runtime has borrowed context"), Owner)) return false;
    const auto Desc = Owner->GetModuleByModuleName(TEXT("Tests.Preprocessor.PathNormalization.WinUse"));
    if (!Test.TestTrue(TEXT("Windows importer uses dotted Runtime module identity"), Desc.IsValid() && Desc->ScriptModule)) return false;
    asIScriptFunction* Function = nullptr;
    for (asUINT Index = 0; Index < Desc->ScriptModule->GetFunctionCount(); ++Index)
    {
        auto* Candidate = Desc->ScriptModule->GetFunctionByIndex(Index);
        if (!Candidate || FCStringAnsi::Strcmp(Candidate->GetName(), "UseShared") || Candidate->GetParamCount() != 0
            || Candidate->GetReturnTypeId() != asTYPEID_INT32 || Candidate->GetObjectType()) continue;
        const char* Namespace = Candidate->GetNamespace(); if (Namespace && *Namespace) continue;
        if (Function) { Test.AddError(TEXT("Ambiguous Windows importer function")); return false; }
        Function = Candidate;
    }
    if (!Test.TestNotNull(TEXT("Original Windows UseShared function exists"), Function)) return false;
    {
        FAngelscriptEngineScope Scope(*Owner);
        asIScriptContext* Context = SDK->CreateContext(); if (!Context) return false;
        ON_SCOPE_EXIT { Context->Release(); };
        if (!Test.TestTrue(TEXT("Original Windows importer prepares"), Context->Prepare(Function) >= 0)
            || !Test.TestEqual(TEXT("Original Windows importer executes"), Context->Execute(), int32(asEXECUTION_FINISHED))) return false;
        Good &= Test.TestEqual(TEXT("Original module dependency returns provider value"), int32(Context->GetReturnDWord()), 11);
    }
    Good &= Test.TestFalse(TEXT("Windows Runtime preserves legacy dormancy"), FAngelscriptEngine::IsInitialized());
    Fixture.StopCompiled();
    if (Good) Test.AddInfo(TEXT("PreprocessorWindowsRuntime OriginalFiles=2 DottedModules=2 UseShared=11 SDKReleased=1"));
    return Good;
}

struct FBindFixture_RuntimePreprocessorPathTests_PreprocessorPaths_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void BackslashRelativePathNormalizesModuleName()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture Engine(*TestRunner);
		{

		FFixtureFile SharedFile(TEXT("Tests\\Preprocessor\\PathNormalization\\WinShared.as"), TEXT(R"(
int SharedValue()
{
    return 11;
}
)"));

		FFixtureFile ImportingFile(TEXT("Tests\\Preprocessor\\PathNormalization\\WinUse.as"), TEXT(R"(
import Tests.Preprocessor.PathNormalization.WinShared;
int UseShared()
{
    return SharedValue();
}
)"));

		TArray<FFixtureFile> Files;
		Files.Emplace(MoveTemp(SharedFile));
		Files.Emplace(MoveTemp(ImportingFile));

		auto Result = RunPreprocess(Engine, Files);

		const FString ModuleNames = FString::JoinBy(
			Result.Modules,
			TEXT(" | "),
			[](const TSharedRef<FAngelscriptModuleDesc>& Module)
			{
				return Module->ModuleName;
			});

		AssertPreprocessSucceeded(*TestRunner, Result);
		AssertModuleCount(*TestRunner, Result, 2);
		AssertErrorCount(*TestRunner, Result, 0);
		AssertNoDiagnostics(*TestRunner, Result);

		const FAngelscriptModuleDesc* SharedModule = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.PathNormalization.WinShared"));
		const FAngelscriptModuleDesc* ImportingModule = AssertModuleExists(
			*TestRunner, Result, TEXT("Tests.Preprocessor.PathNormalization.WinUse"));

		ASSERT_THAT(IsFalse(
			ModuleNames.Contains(TEXT("\\")),
			TEXT("Normalized module names should not preserve raw backslashes")));

		if (SharedModule != nullptr)
		{
			ASSERT_THAT(AreEqual(
				0,
				SharedModule->ImportedModules.Num(),
				TEXT("Normalized provider module should not record any imports")));
		}

		if (ImportingModule != nullptr)
		{
			ASSERT_THAT(AreEqual(
				1,
				ImportingModule->ImportedModules.Num(),
				TEXT("Normalized importer module should record exactly one imported module")));
			ASSERT_THAT(IsTrue(
				ImportingModule->ImportedModules.Contains(TEXT("Tests.Preprocessor.PathNormalization.WinShared")),
				TEXT("Normalized importer module should reference the dotted provider module name")));
			ASSERT_THAT(IsFalse(
				ImportingModule->ImportedModules.Contains(TEXT("Tests\\Preprocessor\\PathNormalization\\WinShared")),
				TEXT("Normalized importer module should not record backslash-based import names")));
		}

        VerifyOriginalWindowsModulesExecute(Engine, Files);
		}
	}

	void FilenameToModuleNameOnlyStripsTerminalExtension()
	{
		FAngelscriptPreprocessor Preprocessor(FAngelscriptPreprocessorContext{});

		const FString FolderAsModuleName    = Preprocessor.FilenameToModuleName(TEXT("Tests/Foo.as/Bar.as"));
		const FString RegularModuleName     = Preprocessor.FilenameToModuleName(TEXT("Tests/Foo/Bar.as"));
		const FString BackslashModuleName   = Preprocessor.FilenameToModuleName(TEXT("Tests\\Foo\\Bar.as"));
		const FString AssetSuffixModuleName = Preprocessor.FilenameToModuleName(TEXT("Tests/Foo.as/Baz.asset.as"));

		ASSERT_THAT(AreEqual(
			FString(TEXT("Tests.Foo.as.Bar")),
			FolderAsModuleName,
			TEXT("FilenameToModuleName should preserve '.as' when it appears in an intermediate path segment")));
		ASSERT_THAT(AreEqual(
			FString(TEXT("Tests.Foo.Bar")),
			RegularModuleName,
			TEXT("FilenameToModuleName should continue normalizing a standard script filename")));
		ASSERT_THAT(AreEqual(
			RegularModuleName,
			BackslashModuleName,
			TEXT("FilenameToModuleName should normalize slash and backslash paths identically")));
		ASSERT_THAT(IsTrue(
			FolderAsModuleName != RegularModuleName,
			TEXT("FilenameToModuleName should keep intermediate '.as' segments distinct from plain folders")));
		ASSERT_THAT(AreEqual(
			FString(TEXT("Tests.Foo.as.Baz.asset")),
			AssetSuffixModuleName,
			TEXT("FilenameToModuleName should strip only the terminal extension from asset-like script filenames")));
	}

};

TEST_CASE("AngelscriptBind.Bindings.PreprocessorPaths.BackslashRelativePathNormalizesModuleName", "[Bindings][PreprocessorPaths]")
{
	FBindFixture_RuntimePreprocessorPathTests_PreprocessorPaths_0 FixtureInstance;
	FixtureInstance.BackslashRelativePathNormalizesModuleName();
}
TEST_CASE("AngelscriptBind.Bindings.PreprocessorPaths.FilenameToModuleNameOnlyStripsTerminalExtension", "[Bindings][PreprocessorPaths]")
{
	FBindFixture_RuntimePreprocessorPathTests_PreprocessorPaths_0 FixtureInstance;
	FixtureInstance.FilenameToModuleNameOnlyStripsTerminalExtension();
}

}
#endif
