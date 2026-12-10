#include "RuntimePreprocessorTestUtils.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptVirtualSourcePathFile
{
using namespace AngelscriptPreprocessorTestUtils;

struct FMemoryProvider final : IAngelscriptSourceProvider
{
    FString OriginalText;
    FString OtherText;
    bool TwoSources = false;
    int32 Finds = 0, Loads = 0;
    void FindSources(const TArray<FAngelscriptSourceRoot>&, bool, bool, TArray<FAngelscriptSource>& Out) override
    {
        ++Finds;
        Out.Add(FAngelscriptSource::FromMemorySource(TEXT("/Angelscript/Memory/Immediate/Snippet_001.as"), OriginalText));
        if (TwoSources) Out.Add(FAngelscriptSource::FromMemorySource(TEXT("/Angelscript/Memory/Immediate/Other.as"), OtherText));
    }
    bool LoadSourceText(const FAngelscriptSource&, FString&) override { ++Loads; return false; }
    bool QuerySourceState(const FAngelscriptSource&, FAngelscriptSourceState&) override { return false; }
};

struct FMemoryRuntime
{
    FAutomationTestBase& Test;
    const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/virtual-memory-runtime") / Id);
    FAngelscriptEngine Runtime;
    explicit FMemoryRuntime(FAutomationTestBase& InTest) : Test(InTest) {}
    bool Start(const TSharedRef<FMemoryProvider>& Provider)
    {
        if (!Test.TestTrue(TEXT("Memory provider request root exists"), IFileManager::Get().MakeDirectory(*Root, true))) return false;
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASVirtualMemory_") + Id;
        Request.SourceProvider = Provider;
        Runtime.Start(Request);
        if (!Runtime.IsReady()) Test.AddInfo(TEXT("VirtualMemoryDiagnostic ") + Runtime.GetDiagnostic());
        return Test.TestTrue(TEXT("Embedded memory source reaches Runtime Ready"), Runtime.IsReady());
    }
    bool Execute(const char* ModuleName, int32 Expected)
    {
        auto* SDK = Runtime.GetScriptEngine(); auto* Module = SDK ? SDK->GetModule(ModuleName) : nullptr;
        if (!Test.TestNotNull(TEXT("Memory module is published"), Module)) return false;
        asIScriptFunction* Function = nullptr;
        for (asUINT Index = 0; Index < Module->GetFunctionCount(); ++Index)
        {
            auto* Candidate = Module->GetFunctionByIndex(Index);
            if (!Candidate || FCStringAnsi::Strcmp(Candidate->GetName(), "Entry") || Candidate->GetParamCount() || Candidate->GetReturnTypeId() != asTYPEID_INT32 || Candidate->GetObjectType()) continue;
            const char* Namespace = Candidate->GetNamespace(); if (Namespace && *Namespace) continue;
            if (Function) { Test.AddError(TEXT("Memory Entry is ambiguous")); return false; }
            Function = Candidate;
        }
        if (!Test.TestNotNull(TEXT("Memory Entry exists"), Function)) return false;
        auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(SDK);
        if (!Test.TestNotNull(TEXT("Memory program is owned by new Runtime context"), Owner)) return false;
        FAngelscriptEngineScope Scope(*Owner);
        asIScriptContext* Context = SDK->CreateContext(); if (!Test.TestNotNull(TEXT("Memory VM context exists"), Context)) return false;
        ON_SCOPE_EXIT { Context->Release(); };
        if (!Test.TestTrue(TEXT("Memory Entry prepares"), Context->Prepare(Function) >= 0) || !Test.TestEqual(TEXT("Memory Entry executes"), Context->Execute(), asEXECUTION_FINISHED)) return false;
        return Test.TestEqual(TEXT("Memory Entry returns actual value"), int32(Context->GetReturnDWord()), Expected);
    }
    ~FMemoryRuntime() { Runtime.Stop(); Test.TestEqual(TEXT("Memory Runtime balances SDK ownership"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount()); }
};

struct FBindFixture_RuntimeVirtualSourcePathTests_VirtualSourcePaths_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void AddFileEmitsGameVirtualPathMetadata()
	{
		using namespace PreprocessorTestHelpers;

		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);

		FFixtureFile File(TEXT("Tests/VirtualPath/AddFile.as"), TEXT(R"(
int Entry()
{
	return 9;
}
)"));

		const FAngelscriptSource Sources[] = {
			FAngelscriptSource::FromGameFile(File.RelativePath, File.AbsolutePath),
		};
		const FSession Session = RunSinglePassLowering(
			Engine, Sources, FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext());

		ASSERT_THAT(IsTrue(Session.Result.bSuccess, TEXT("AddFile source should preprocess")));
		const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules = Session.Result.Modules;
		const FAngelscriptPreprocessorSummary& Summary = Session.Result.Summary;

		ASSERT_THAT(AreEqual(1, Summary.Files.Num(), TEXT("Summary should contain one file")));
		if (Summary.Files.Num() == 1)
		{
			ASSERT_THAT(AreEqual(
				FString(TEXT("/Angelscript/Game/Tests/VirtualPath/AddFile.as")),
				Summary.Files[0].VirtualPath,
				TEXT("AddFile should synthesize a game virtual path")));
		}

		const FAngelscriptModuleDesc* Module = nullptr;
		for (const TSharedRef<FAngelscriptModuleDesc>& Candidate : Modules)
		{
			if (Candidate->ModuleName == TEXT("Tests.VirtualPath.AddFile"))
			{
				Module = &Candidate.Get();
				break;
			}
		}
		ASSERT_THAT(IsNotNull(Module, TEXT("AddFile module should be emitted")));
		if (Module != nullptr)
		{
			ASSERT_THAT(AreEqual(1, Module->Code.Num(), TEXT("Module should contain one code section")));
			if (Module->Code.Num() == 1)
			{
				ASSERT_THAT(AreEqual(
					FString(TEXT("/Angelscript/Game/Tests/VirtualPath/AddFile.as")),
					Module->Code[0].VirtualPath,
					TEXT("Code section should carry virtual path")));
			}
		}

		TestRunner->AddInfo(TEXT("VirtualPathDisk OriginalGameMetadata=1"));
		}
	}

	void AddSourcePreprocessesMemoryText()
	{
		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		FAngelscriptEngineScope EngineScope(Engine);
		const FAngelscriptSource Sources[] = {
			FAngelscriptSource::FromMemorySource(
				TEXT("/Angelscript/Memory/Immediate/Snippet_001.as"),
				TEXT(R"(
int Entry()
{
	return 11;
}
)"))
		};
		const PreprocessorTestHelpers::FSession Session = PreprocessorTestHelpers::RunSinglePassLowering(
			Engine, Sources, FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext());

		ASSERT_THAT(IsTrue(Session.Result.bSuccess, TEXT("Memory source should preprocess")));
		const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules = Session.Result.Modules;
		ASSERT_THAT(AreEqual(1, Modules.Num(), TEXT("Memory source should emit one module")));

		if (Modules.Num() == 1)
		{
			const FAngelscriptModuleDesc& Module = Modules[0].Get();
			ASSERT_THAT(AreEqual(
				FString(TEXT("Angelscript.Memory.Immediate.Snippet_001")),
				Module.ModuleName,
				TEXT("Memory module name should be isolated")));
			ASSERT_THAT(AreEqual(1, Module.Code.Num(), TEXT("Memory module should contain one code section")));
			if (Module.Code.Num() == 1)
			{
				ASSERT_THAT(AreEqual(
					FString(TEXT("/Angelscript/Memory/Immediate/Snippet_001.as")),
					Module.Code[0].VirtualPath,
					TEXT("Memory section should use virtual path metadata")));
				ASSERT_THAT(AreEqual(
					FString(),
					Module.Code[0].AbsoluteFilename,
					TEXT("Memory section should have no physical filename")));
			}
		}

		const FAngelscriptPreprocessorSummary& Summary = Session.Result.Summary;
		ASSERT_THAT(AreEqual(1, Summary.Files.Num(), TEXT("Memory summary should contain one file")));
		if (Summary.Files.Num() == 1)
		{
			ASSERT_THAT(AreEqual(
				FString(TEXT("/Angelscript/Memory/Immediate/Snippet_001.as")),
				Summary.Files[0].VirtualPath,
				TEXT("Memory summary should carry virtual path")));
		}
		TestRunner->AddInfo(TEXT("VirtualPathMemory OriginalModuleAndMetadata=1 PhysicalFilenameEmpty=1"));
	}

	void AddSourceRejectsInvalidVirtualPathDescriptor()
	{
		FRuntimeLiteralFixture RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.EnsurePreprocessOwner()) return;
		FAngelscriptEngine& Engine = *RuntimeOwner.PreprocessContext();
		FAngelscriptEngineScope EngineScope(Engine);
		FAngelscriptSource InvalidSource;
		InvalidSource.SourceText = TEXT(R"(
int Entry()
{
	return 13;
}
)");
		InvalidSource.bHasSourceText = true;

		const PreprocessorTestHelpers::FSession Session = PreprocessorTestHelpers::RunSinglePassLowering(
			Engine, MakeArrayView(&InvalidSource, 1), FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext());

		ASSERT_THAT(IsFalse(Session.Result.bSuccess, TEXT("Invalid source descriptor should fail preprocessing before source text is compiled")));
		ASSERT_THAT(AreEqual(0, Session.Result.Modules.Num(), TEXT("Invalid source descriptor should not emit modules")));
		ASSERT_THAT(IsTrue(PreprocessorTestHelpers::AssertDiagnosticContains(*TestRunner, Session.Result, TEXT("Invalid Angelscript source descriptor")),
			TEXT("Invalid source descriptor should report an invalid descriptor diagnostic")));

		const FAngelscriptPreprocessorSummary& Summary = Session.Result.Summary;
		ASSERT_THAT(IsTrue(Summary.bHasError, TEXT("Invalid source descriptor should mark the preprocessor as failed")));
		ASSERT_THAT(AreEqual(0, Summary.Files.Num(), TEXT("Invalid source descriptor should not appear in the file summary")));
		TestRunner->AddInfo(TEXT("VirtualPathInvalid Rejected=1 Modules0=1 ErrorSummary=1 Files0=1"));
	}


    void EmbeddedMemorySourceExecutesWithoutProviderReload()
    {
        FMemoryRuntime Owner(*TestRunner);
        auto Provider = MakeShared<FMemoryProvider>();
        Provider->OriginalText = TEXT(R"(
int Entry()
{
	return 11;
}
)");
        if (!Owner.Start(Provider)) return;
        bool Good = Owner.Execute("Angelscript.Memory.Immediate.Snippet_001", 11);
        Good &= TestRunner->TestEqual(TEXT("Embedded memory source never asks provider to load text"), Provider->Loads, 0);
        const auto Unchanged = Owner.Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
        Good &= TestRunner->TestTrue(TEXT("Unchanged memory source does not swap generation"), Unchanged == EAngelscriptSourceReloadResult::NoChanges);
        Provider->OriginalText = TEXT("int Entry(){return 17;}");
        const auto Changed = Owner.Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
        Good &= TestRunner->TestTrue(TEXT("Changed embedded source applies through same Runtime"), Changed == EAngelscriptSourceReloadResult::Applied);
        if (Changed == EAngelscriptSourceReloadResult::Applied) Good &= Owner.Execute("Angelscript.Memory.Immediate.Snippet_001", 17);
        Good &= TestRunner->TestEqual(TEXT("Compatible memory reload still bypasses provider load"), Provider->Loads, 0);
        if (Good) TestRunner->AddInfo(TEXT("VirtualMemoryRuntime Entry11Then17=1 NoChangesThenApplied=1 ProviderLoads0=1"));
    }

    void EmbeddedMemorySourcesKeepIndependentHashes()
    {
        FMemoryRuntime Owner(*TestRunner);
        auto Provider = MakeShared<FMemoryProvider>();
        Provider->OriginalText = TEXT(R"(
int Entry()
{
	return 11;
}
)");
        Provider->OtherText = TEXT("int Entry(){return 17;}"); Provider->TwoSources = true;
        if (!Owner.Start(Provider)) return;
        bool Good = Owner.Execute("Angelscript.Memory.Immediate.Snippet_001", 11);
        Good &= Owner.Execute("Angelscript.Memory.Immediate.Other", 17);
        Provider->OtherText = TEXT("int Entry(){return 19;}");
        const auto Changed = Owner.Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
        Good &= TestRunner->TestTrue(TEXT("Changing earlier memory path is detected independently"), Changed == EAngelscriptSourceReloadResult::Applied);
        if (Changed == EAngelscriptSourceReloadResult::Applied)
        {
            Good &= Owner.Execute("Angelscript.Memory.Immediate.Snippet_001", 11);
            Good &= Owner.Execute("Angelscript.Memory.Immediate.Other", 19);
        }
        Good &= TestRunner->TestEqual(TEXT("Both memory sources bypass provider loads"), Provider->Loads, 0);
        if (Good) TestRunner->AddInfo(TEXT("VirtualMemoryHashes Modules2=1 Unchanged11=1 Other17Then19=1 ProviderLoads0=1"));
    }

};

TEST_CASE("AngelscriptBind.Bindings.VirtualSourcePaths.AddFileEmitsGameVirtualPathMetadata", "[Bindings][VirtualSourcePaths]")
{
	FBindFixture_RuntimeVirtualSourcePathTests_VirtualSourcePaths_0 FixtureInstance;
	FixtureInstance.AddFileEmitsGameVirtualPathMetadata();
}
TEST_CASE("AngelscriptBind.Bindings.VirtualSourcePaths.AddSourcePreprocessesMemoryText", "[Bindings][VirtualSourcePaths]")
{
	FBindFixture_RuntimeVirtualSourcePathTests_VirtualSourcePaths_0 FixtureInstance;
	FixtureInstance.AddSourcePreprocessesMemoryText();
}
TEST_CASE("AngelscriptBind.Bindings.VirtualSourcePaths.AddSourceRejectsInvalidVirtualPathDescriptor", "[Bindings][VirtualSourcePaths]")
{
	FBindFixture_RuntimeVirtualSourcePathTests_VirtualSourcePaths_0 FixtureInstance;
	FixtureInstance.AddSourceRejectsInvalidVirtualPathDescriptor();
}
TEST_CASE("AngelscriptBind.Bindings.VirtualSourcePaths.EmbeddedMemorySourceExecutesWithoutProviderReload", "[Bindings][VirtualSourcePaths]")
{
	FBindFixture_RuntimeVirtualSourcePathTests_VirtualSourcePaths_0 FixtureInstance;
	FixtureInstance.EmbeddedMemorySourceExecutesWithoutProviderReload();
}
TEST_CASE("AngelscriptBind.Bindings.VirtualSourcePaths.EmbeddedMemorySourcesKeepIndependentHashes", "[Bindings][VirtualSourcePaths]")
{
	FBindFixture_RuntimeVirtualSourcePathTests_VirtualSourcePaths_0 FixtureInstance;
	FixtureInstance.EmbeddedMemorySourcesKeepIndependentHashes();
}

}
#endif
