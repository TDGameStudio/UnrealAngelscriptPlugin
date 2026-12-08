#include "RuntimePreprocessorTestUtils.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptSourceProviderFile
{
using namespace AngelscriptPreprocessorTestUtils;

struct FProviderRuntime
{
    FAutomationTestBase& Test;
    const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
    const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/source-provider-owners") / Id);
    const FString SeedFile = Root / TEXT("Owner.as");
    FAngelscriptEngine Runtime;
    explicit FProviderRuntime(FAutomationTestBase& InTest) : Test(InTest) {}
    bool Start(TSharedPtr<IAngelscriptSourceProvider> Provider = {}, bool ExpectReady = true)
    {
        if (!Test.TestTrue(TEXT("Provider owner root exists"), IFileManager::Get().MakeDirectory(*Root, true))
            || !Test.TestTrue(TEXT("Provider owner seed reaches disk"), FFileHelper::SaveStringToFile(TEXT("int Entry(){return 0;}"), *SeedFile))) return false;
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASProviderOwner_") + Id;
        Request.SourceProvider = MoveTemp(Provider);
        Runtime.Start(Request);
        if (!Runtime.IsReady()) Test.AddInfo(TEXT("SourceProviderStartupDiagnostic ") + Runtime.GetDiagnostic());
        return ExpectReady ? Test.TestTrue(TEXT("Source provider fixture uses real new Runtime startup"), Runtime.IsReady()) : Runtime.IsReady();
    }
    FAngelscriptEngine& Context() const
    {
        auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.GetScriptEngine());
        check(Owner); return *Owner;
    }
    bool Execute(const char* ModuleName, int32 Expected)
    {
        auto* SDK = Runtime.GetScriptEngine(); auto* Module = SDK ? SDK->GetModule(ModuleName) : nullptr;
        if (!Test.TestNotNull(TEXT("Provider program module exists"), Module)) return false;
        asIScriptFunction* Function = nullptr;
        for (asUINT Index = 0; Index < Module->GetFunctionCount(); ++Index)
        {
            auto* Candidate = Module->GetFunctionByIndex(Index);
            if (!Candidate || FCStringAnsi::Strcmp(Candidate->GetName(), "Entry") || Candidate->GetParamCount() || Candidate->GetReturnTypeId() != asTYPEID_INT32 || Candidate->GetObjectType()) continue;
            const char* Namespace = Candidate->GetNamespace(); if (Namespace && *Namespace) continue;
            if (Function) { Test.AddError(TEXT("Provider Entry is ambiguous")); return false; }
            Function = Candidate;
        }
        if (!Test.TestNotNull(TEXT("Provider Entry is published"), Function)) return false;
        FAngelscriptEngineScope Scope(Context());
        asIScriptContext* Call = SDK->CreateContext(); if (!Test.TestNotNull(TEXT("Provider VM context exists"), Call)) return false;
        ON_SCOPE_EXIT { Call->Release(); };
        if (!Test.TestTrue(TEXT("Provider Entry prepares"), Call->Prepare(Function) >= 0) || !Test.TestEqual(TEXT("Provider Entry executes"), Call->Execute(), asEXECUTION_FINISHED)) return false;
        return Test.TestEqual(TEXT("Original provider Entry returns its value"), int32(Call->GetReturnDWord()), Expected);
    }
    ~FProviderRuntime() { Runtime.Stop(); Test.TestEqual(TEXT("Provider fixture balances SDK ownership"), Runtime.GetNativeEngineReleaseCount(), Runtime.GetNativeEngineCreateCount()); }
};

struct FBindFixture_RuntimeSourceProviderTests_SourceProviders_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
private:
static FString NormalizePath(const FString& InPath)
{
	FString Normalized = InPath;
	FPaths::NormalizeFilename(Normalized);
	Normalized.ReplaceInline(TEXT("\\"), TEXT("/"));
	return Normalized;
}

const FString OwnedDiskFixtureRoot = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/source-provider-disk") / FGuid::NewGuid().ToString(EGuidFormats::Digits));

FString GetProviderFixtureRoot() const
{
	return NormalizePath(OwnedDiskFixtureRoot);
}

void CleanProviderFixtureRoot() const
{
	const FString Root = FPaths::ConvertRelativePathToFull(GetProviderFixtureRoot());
	const FString Base = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/source-provider-disk"));
	check(FPaths::IsUnderDirectory(Root, Base));
	IFileManager::Get().DeleteDirectory(*Root, false, true);
}

static bool WriteProviderFixtureFile(const FString& AbsoluteRoot, const FString& RelativePath, const FString& Content, FString& OutAbsolutePath)
{
	OutAbsolutePath = NormalizePath(FPaths::Combine(AbsoluteRoot, RelativePath));
	IFileManager::Get().MakeDirectory(*FPaths::GetPath(OutAbsolutePath), true);
	return FFileHelper::SaveStringToFile(Content, *OutAbsolutePath, FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
}

struct FRecordingSourceProvider final : IAngelscriptSourceProvider
{
    static FAngelscriptSource Clone(const FAngelscriptSource& Input)
    {
        FAngelscriptSource Result;
        Result.VirtualPath = Input.VirtualPath; Result.Path = Input.Path;
        Result.ModuleName = Input.ModuleName; Result.RelativeFilename = Input.RelativeFilename;
        Result.AbsoluteFilename = Input.AbsoluteFilename;
        Result.SourceText = Input.SourceText;
        Result.SourceKind = Input.SourceKind; Result.bHasSourceText = Input.bHasSourceText;
        return Result;
    }
	TArray<FAngelscriptSource> Sources;
	TMap<FString, FString> SourceTextByVirtualPath;
	int32 FindSourcesCallCount = 0;
	int32 LoadSourceTextCallCount = 0;
	int32 QuerySourceStateCallCount = 0;

	virtual void FindSources(
		const TArray<FAngelscriptSourceRoot>& ScriptRoots,
		bool bSkipDevelopmentScripts,
		bool bSkipEditorScripts,
		TArray<FAngelscriptSource>& OutSources) override
	{
		++FindSourcesCallCount;
		LastScriptRoots = ScriptRoots;
		bLastSkipDevelopmentScripts = bSkipDevelopmentScripts;
		bLastSkipEditorScripts = bSkipEditorScripts;
		for (const auto& Source : Sources) OutSources.Add(Clone(Source));
	}

	virtual bool LoadSourceText(const FAngelscriptSource& Source, FString& OutSourceText) override
	{
		++LoadSourceTextCallCount;
		const FString* Text = SourceTextByVirtualPath.Find(Source.VirtualPath.ToString());
		if (Text == nullptr)
		{
			return false;
		}
		OutSourceText = *Text;
		return true;
	}

	virtual bool QuerySourceState(const FAngelscriptSource& Source, FAngelscriptSourceState& OutState) override
	{
		++QuerySourceStateCallCount;
		OutState.Timestamp = FDateTime(2026, 6, 16, 10, 0, 0);
		OutState.ContentHash = GetTypeHash(Source.VirtualPath.ToString());
		OutState.bHasContentHash = true;
		return true;
	}

	TArray<FAngelscriptSourceRoot> LastScriptRoots;
	bool bLastSkipDevelopmentScripts = false;
	bool bLastSkipEditorScripts = false;
};

bool StartRecordingOwner(FProviderRuntime& Owner, const TSharedRef<FRecordingSourceProvider>& Provider)
{
    auto SavedSources = MoveTemp(Provider->Sources);
    auto SavedText = MoveTemp(Provider->SourceTextByVirtualPath);
    ON_SCOPE_EXIT
    {
        Provider->Sources = MoveTemp(SavedSources);
        Provider->SourceTextByVirtualPath = MoveTemp(SavedText);
    };
    const auto Seed = FAngelscriptSource::FromGameFile(TEXT("Owner.as"), Owner.SeedFile);
    Provider->Sources.Add(FRecordingSourceProvider::Clone(Seed));
    Provider->SourceTextByVirtualPath.Add(Seed.VirtualPath.ToString(), TEXT("int Entry(){return 0;}"));
    if (!Owner.Start(Provider)) return false;
    bool Good = TestRunner->TestTrue(TEXT("New Runtime context keeps exact injected provider"), Owner.Context().GetSourceProvider() == &Provider.Get());
    Good &= TestRunner->TestEqual(TEXT("Owner startup uses injected discovery exactly once"), Provider->FindSourcesCallCount, 1);
    Good &= TestRunner->TestEqual(TEXT("Owner startup consumes injected source text once"), Provider->LoadSourceTextCallCount, 1);
    Provider->FindSourcesCallCount = 0; Provider->LoadSourceTextCallCount = 0; Provider->QuerySourceStateCallCount = 0;
    return Good;
}

public:
    void RuntimeContextDiscoversConfiguredSources()
    {
        FRuntimeLiteralFixture Owner(*TestRunner);
        if (!Owner.EnsurePreprocessOwner()) return;
        FAngelscriptEngine* Context = Owner.PreprocessContext();
        if (!TestRunner->TestNotNull(TEXT("New Runtime exposes its owned compatibility context"), Context)) return;
        if (!TestRunner->TestNotNull(TEXT("New Runtime context owns a source provider"), Context->GetSourceProvider())) return;
        const auto* SDK = Owner.PreprocessOwner.GetScriptEngine();
        TGuardValue<bool> EditorScripts(Context->bUseEditorScripts, true);
        TArray<FAngelscriptSource> Sources;
        Context->FindAllScriptSources(Sources);
        if (!TestRunner->TestEqual(TEXT("New Runtime discovers its configured bootstrap file"), Sources.Num(), 1)) return;
        TestRunner->TestEqual(TEXT("Configured root preserves canonical game virtual path"), Sources[0].VirtualPath.ToString(), FString(TEXT("/Angelscript/Game/Owner.as")));
        TestRunner->TestTrue(TEXT("Discovery preserves its current SDK owner"), Owner.PreprocessOwner.GetScriptEngine() == SDK);
        TestRunner->TestEqual(TEXT("Discovery never creates a second SDK"), Owner.PreprocessOwner.GetNativeEngineCreateCount(), uint32(1));
        TestRunner->AddInfo(TEXT("SourceProviderRuntimeDiscovery ConfiguredFiles=1 CanonicalPath=1 SingleSdk=1"));
    }

	void EngineDiscoveryUsesInjectedSourceProvider()
	{
TSharedRef<FRecordingSourceProvider> Provider = MakeShared<FRecordingSourceProvider>();
		Provider->Sources.Add(FAngelscriptSource::FromGameFile(
			TEXT("Gameplay/Player.as"),
			TEXT("J:/ProviderProject/Script/Gameplay/Player.as")));
		Provider->Sources.Add(FAngelscriptSource::FromPluginFile(
			TEXT("Inventory"),
			TEXT("Gameplay/Item.as"),
			TEXT("J:/ProviderProject/Plugins/Inventory/Script/Gameplay/Item.as")));

		FAngelscriptEngineDependencies Dependencies = FAngelscriptEngineDependencies::CreateDefault();
		Dependencies.SourceProvider = Provider;

		FProviderRuntime RuntimeOwner(*TestRunner);
		if (!StartRecordingOwner(RuntimeOwner, Provider)) return;
		FAngelscriptEngine& Engine = RuntimeOwner.Context();
		TGuardValue<TArray<FAngelscriptSourceRoot>> DiscoveryRoots(Engine.AllScriptRoots, {});
		Engine.AllScriptRoots.Add(FAngelscriptSourceRoot::FromGameRoot(TEXT("J:/ProviderProject/Script")));
		Engine.AllScriptRoots.Add(FAngelscriptSourceRoot::FromPluginRoot(TEXT("Inventory"), TEXT("J:/ProviderProject/Plugins/Inventory/Script")));

		TGuardValue<bool> UseEditorScriptsGuard(Engine.bUseEditorScripts, false);

		TArray<FAngelscriptSource> Sources;
		Engine.FindAllScriptSources(Sources);

		ASSERT_THAT(AreEqual(1, Provider->FindSourcesCallCount, TEXT("Discovery should ask the injected provider once")));
		ASSERT_THAT(AreEqual(2, Sources.Num(), TEXT("Provider-backed discovery should return the provider sources")));
		ASSERT_THAT(AreEqual(2, Provider->LastScriptRoots.Num(), TEXT("Provider should receive the effective script roots")));
		ASSERT_THAT(IsTrue(Provider->bLastSkipDevelopmentScripts, TEXT("Provider discovery should inherit development-script skip flag")));
		ASSERT_THAT(IsTrue(Provider->bLastSkipEditorScripts, TEXT("Provider discovery should inherit editor-script skip flag")));

		ASSERT_THAT(AreEqual(
			FString(TEXT("/Angelscript/Game/Gameplay/Player.as")),
			Sources[0].VirtualPath.ToString(),
			TEXT("Game source should keep its canonical virtual path")));
		ASSERT_THAT(AreEqual(
			FString(TEXT("/Angelscript/Plugin/Inventory/Gameplay/Item.as")),
			Sources[1].VirtualPath.ToString(),
			TEXT("Plugin source should keep its canonical virtual path")));

		TArray<FAngelscriptEngine::FFilenamePair> FilenamePairs;
		Engine.FindAllScriptFilenames(FilenamePairs);
		ASSERT_THAT(AreEqual(2, FilenamePairs.Num(), TEXT("Filename compatibility adapter should use provider-backed discovery")));
		ASSERT_THAT(AreEqual(
			FString(TEXT("/Angelscript/Plugin/Inventory/Gameplay/Item.as")),
			FilenamePairs[1].VirtualPath,
			TEXT("Filename adapter should preserve provider virtual path")));
		TestRunner->AddInfo(TEXT("SourceProviderDiscovery OriginalPathsAndFlags=1 ExactInjectedOwner=1"));
	}

	void PreprocessorLoadsDiskBackedSourceThroughProvider()
	{
TSharedRef<FRecordingSourceProvider> Provider = MakeShared<FRecordingSourceProvider>();
		const FAngelscriptSource Source = FAngelscriptSource::FromGameFile(
			TEXT("Provider/Loaded.as"),
			TEXT("J:/ProviderProject/Script/Provider/Loaded.as"));
		Provider->SourceTextByVirtualPath.Add(Source.VirtualPath.ToString(), TEXT(R"(
int Entry()
{
	return 31;
}
)"));

		FProviderRuntime RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.Start()) return;
		FAngelscriptEngineScope Scope(RuntimeOwner.Context());
		const PreprocessorTestHelpers::FSession Session = PreprocessorTestHelpers::RunSinglePassLowering(
			RuntimeOwner.Context(),
			MakeArrayView(&Source, 1),
			FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext(),
			&Provider.Get());

		ASSERT_THAT(IsTrue(Session.Result.bSuccess, TEXT("Provider-loaded source should preprocess")));
		ASSERT_THAT(AreEqual(1, Provider->LoadSourceTextCallCount, TEXT("Provider should be asked to load disk-backed source once")));

		const TArray<TSharedRef<FAngelscriptModuleDesc>>& Modules = Session.Result.Modules;
		ASSERT_THAT(AreEqual(1, Modules.Num(), TEXT("Provider-loaded source should emit one module")));
		if (Modules.Num() != 1 || Modules[0]->Code.Num() != 1) { TestRunner->AddError(TEXT("Original provider module/code section missing")); return; }
		ASSERT_THAT(AreEqual(FString(TEXT("Provider.Loaded")), Modules[0]->ModuleName, TEXT("Provider-loaded module should keep the source module name")));
		ASSERT_THAT(AreEqual(Source.VirtualPath.ToString(), Modules[0]->Code[0].VirtualPath, TEXT("Provider-loaded module should keep source virtual path")));
		TestRunner->AddInfo(TEXT("SourceProviderDiskText OriginalLoadCalls=1 ModuleAndVirtualPath=1"));
	}

	void PreprocessorBypassesProviderForMemorySource()
	{
TSharedRef<FRecordingSourceProvider> Provider = MakeShared<FRecordingSourceProvider>();

		FProviderRuntime RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.Start()) return;
		FAngelscriptEngineScope Scope(RuntimeOwner.Context());
		const FAngelscriptSource Sources[] = {
			FAngelscriptSource::FromMemorySource(
				TEXT("/Angelscript/Memory/Immediate/ProviderBypass.as"),
				TEXT(R"(
int Entry()
{
	return 37;
}
)"))
		};
		const PreprocessorTestHelpers::FSession Session = PreprocessorTestHelpers::RunSinglePassLowering(
			RuntimeOwner.Context(),
			Sources,
			FAngelscriptPreprocessorContext::CreateFromCurrentEngineContext(),
			&Provider.Get());

		ASSERT_THAT(IsTrue(Session.Result.bSuccess, TEXT("Memory source should preprocess without provider text loading")));
		ASSERT_THAT(AreEqual(0, Provider->LoadSourceTextCallCount, TEXT("Provider should not load memory-backed source text")));
		TestRunner->AddInfo(TEXT("SourceProviderMemory OriginalLoadCalls=0"));
	}

	void DiskProviderDiscoversProjectPluginAndLegacyRoots()
	{
CleanProviderFixtureRoot();
		ON_SCOPE_EXIT
		{
			CleanProviderFixtureRoot();
		};

		const FString FixtureRoot = GetProviderFixtureRoot();
		const FString ProjectRoot = NormalizePath(FixtureRoot / TEXT("ProjectScript"));
		const FString PluginRoot = NormalizePath(FixtureRoot / TEXT("InventoryScript"));
		const FString LegacyRoot = NormalizePath(FixtureRoot / TEXT("LegacyScript"));

		FString ProjectScriptPath;
		FString PluginScriptPath;
		FString LegacyScriptPath;
		if (!this->Assert.IsTrue(
				WriteProviderFixtureFile(ProjectRoot, TEXT("Gameplay/Player.as"), TEXT("int PlayerEntry() { return 1; }"), ProjectScriptPath),
				TEXT("Project provider fixture should write a script file"))
			|| !this->Assert.IsTrue(
				WriteProviderFixtureFile(PluginRoot, TEXT("Gameplay/Item.as"), TEXT("int ItemEntry() { return 2; }"), PluginScriptPath),
				TEXT("Plugin provider fixture should write a script file"))
			|| !this->Assert.IsTrue(
				WriteProviderFixtureFile(LegacyRoot, TEXT("Gameplay/Legacy.as"), TEXT("int LegacyEntry() { return 3; }"), LegacyScriptPath),
				TEXT("Legacy provider fixture should write a script file")))
		{
			return;
		}

		FProviderRuntime RuntimeOwner(*TestRunner);
		if (!RuntimeOwner.Start()) return;
		FAngelscriptEngine& Engine = RuntimeOwner.Context();
		Engine.AllScriptRoots = {
			FAngelscriptSourceRoot::FromGameRoot(ProjectRoot),
			FAngelscriptSourceRoot::FromPluginRoot(TEXT("Inventory"), PluginRoot),
		};
		TGuardValue<bool> UseEditorScriptsGuard(Engine.bUseEditorScripts, true);

		TArray<FAngelscriptSource> Sources;
		Engine.FindAllScriptSources(Sources);

		TMap<FString, FAngelscriptSource> SourcesByVirtualPath;
		for (const FAngelscriptSource& Source : Sources)
		{
			SourcesByVirtualPath.Add(Source.VirtualPath.ToString(), FRecordingSourceProvider::Clone(Source));
		}

		ASSERT_THAT(IsTrue(
			SourcesByVirtualPath.Contains(TEXT("/Angelscript/Game/Gameplay/Player.as")),
			TEXT("Disk provider should discover project root as /Angelscript/Game")));
		ASSERT_THAT(IsTrue(
			SourcesByVirtualPath.Contains(TEXT("/Angelscript/Plugin/Inventory/Gameplay/Item.as")),
			TEXT("Disk provider should discover plugin root with plugin mount name")));

		Engine.AllScriptRoots = {
			FAngelscriptSourceRoot::FromPluginRoot(TEXT("StalePlugin"), ProjectRoot),
		};
		Engine.AllRootPaths = {
			LegacyRoot,
		};

		TArray<FAngelscriptEngine::FFilenamePair> FilenamePairs;
		Engine.FindAllScriptFilenames(FilenamePairs);

		ASSERT_THAT(AreEqual(1, FilenamePairs.Num(), TEXT("Legacy AllRootPaths fallback should still discover one source")));
		ASSERT_THAT(AreEqual(
			FString(TEXT("/Angelscript/Game/Gameplay/Legacy.as")),
			FilenamePairs[0].VirtualPath,
			TEXT("Legacy AllRootPaths fallback should synthesize game virtual path metadata")));
		ASSERT_THAT(AreEqual(
			LegacyScriptPath,
			NormalizePath(FilenamePairs[0].AbsolutePath),
			TEXT("Legacy AllRootPaths fallback should keep the legacy absolute path")));
		TestRunner->TestEqual(TEXT("Compatibility discovery does not change Runtime configured root"), RuntimeOwner.Runtime.GetSourceRoots().Num(), 1);
		TestRunner->TestEqual(TEXT("Compatibility discovery does not restart Runtime discovery"), RuntimeOwner.Runtime.GetDiscoveredSourceCount(), 1);
		TestRunner->AddInfo(TEXT("SourceProviderDiskRoots GamePluginAndLegacyAdapter=1 StartupRootsUntouched=1"));
	}


    void InjectedProviderIsUsedByCompatibleReload()
    {
        FProviderRuntime Owner(*TestRunner);
        auto Provider = MakeShared<FRecordingSourceProvider>();
        const auto Source = FAngelscriptSource::FromGameFile(TEXT("Provided.as"), Owner.Root / TEXT("Provided.as"));
        Provider->Sources.Add(FRecordingSourceProvider::Clone(Source));
        Provider->SourceTextByVirtualPath.Add(Source.VirtualPath.ToString(), TEXT("int Entry(){return 31;}"));
        if (!Owner.Start(Provider)) return;
        bool Good = Owner.Execute("Provided", 31);
        const auto* SDK = Owner.Runtime.GetScriptEngine();
        Provider->SourceTextByVirtualPath[Source.VirtualPath.ToString()] = TEXT("int Entry(){return 37;}");
        const auto Reload = Owner.Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
        Good &= TestRunner->TestTrue(TEXT("Provider text body change applies through compatible reload"), Reload == EAngelscriptSourceReloadResult::Applied);
        if (Reload == EAngelscriptSourceReloadResult::Applied) Good &= Owner.Execute("Provided", 37);
        Good &= TestRunner->TestTrue(TEXT("Provider reload preserves SDK owner"), Owner.Runtime.GetScriptEngine() == SDK);
        Good &= TestRunner->TestTrue(TEXT("Reload consumes the same injected provider"), Owner.Context().GetSourceProvider() == &Provider.Get());
        Good &= TestRunner->TestEqual(TEXT("Initial load and reload each discover through provider"), Provider->FindSourcesCallCount, 2);
        Good &= TestRunner->TestEqual(TEXT("Initial load and reload each read provider text"), Provider->LoadSourceTextCallCount, 2);
        if (Good) TestRunner->AddInfo(TEXT("SourceProviderReload Entry31Then37=1 SameProvider=1 SameSdk=1 Find2Load2=1"));
    }

    void InjectedSourceReadFailureDoesNotPublish()
    {
        FProviderRuntime Owner(*TestRunner);
        auto Provider = MakeShared<FRecordingSourceProvider>();
        Provider->Sources.Add(FAngelscriptSource::FromGameFile(TEXT("Missing.as"), Owner.Root / TEXT("Missing.as")));
        const bool Ready = Owner.Start(Provider, false);
        TestRunner->TestFalse(TEXT("Missing injected source cannot become Ready"), Ready);
        TestRunner->TestTrue(TEXT("Missing injected text retains source-read diagnostic"), Owner.Runtime.GetDiagnostic().Contains(TEXT("Could not read Runtime source:")));
        TestRunner->TestEqual(TEXT("Missing injected text publishes no modules"), Owner.Runtime.GetPublishedModuleCount(), 0);
        TestRunner->TestNull(TEXT("Missing injected text releases SDK"), Owner.Runtime.GetScriptEngine());
        TestRunner->TestEqual(TEXT("Missing injected text balances SDK ownership"), Owner.Runtime.GetNativeEngineReleaseCount(), Owner.Runtime.GetNativeEngineCreateCount());
        TestRunner->AddInfo(TEXT("SourceProviderFailure NoPublication=1 SdkReleased=1 ExactDiagnostic=1"));
    }

};

TEST_CASE("AngelscriptBind.Bindings.SourceProviders.RuntimeContextDiscoversConfiguredSources", "[Bindings][SourceProviders]")
{
	FBindFixture_RuntimeSourceProviderTests_SourceProviders_0 FixtureInstance;
	FixtureInstance.RuntimeContextDiscoversConfiguredSources();
}
TEST_CASE("AngelscriptBind.Bindings.SourceProviders.EngineDiscoveryUsesInjectedSourceProvider", "[Bindings][SourceProviders]")
{
	FBindFixture_RuntimeSourceProviderTests_SourceProviders_0 FixtureInstance;
	FixtureInstance.EngineDiscoveryUsesInjectedSourceProvider();
}
TEST_CASE("AngelscriptBind.Bindings.SourceProviders.PreprocessorLoadsDiskBackedSourceThroughProvider", "[Bindings][SourceProviders]")
{
	FBindFixture_RuntimeSourceProviderTests_SourceProviders_0 FixtureInstance;
	FixtureInstance.PreprocessorLoadsDiskBackedSourceThroughProvider();
}
TEST_CASE("AngelscriptBind.Bindings.SourceProviders.PreprocessorBypassesProviderForMemorySource", "[Bindings][SourceProviders]")
{
	FBindFixture_RuntimeSourceProviderTests_SourceProviders_0 FixtureInstance;
	FixtureInstance.PreprocessorBypassesProviderForMemorySource();
}
TEST_CASE("AngelscriptBind.Bindings.SourceProviders.DiskProviderDiscoversProjectPluginAndLegacyRoots", "[Bindings][SourceProviders]")
{
	FBindFixture_RuntimeSourceProviderTests_SourceProviders_0 FixtureInstance;
	FixtureInstance.DiskProviderDiscoversProjectPluginAndLegacyRoots();
}
TEST_CASE("AngelscriptBind.Bindings.SourceProviders.InjectedProviderIsUsedByCompatibleReload", "[Bindings][SourceProviders]")
{
	FBindFixture_RuntimeSourceProviderTests_SourceProviders_0 FixtureInstance;
	FixtureInstance.InjectedProviderIsUsedByCompatibleReload();
}
TEST_CASE("AngelscriptBind.Bindings.SourceProviders.InjectedSourceReadFailureDoesNotPublish", "[Bindings][SourceProviders]")
{
	FBindFixture_RuntimeSourceProviderTests_SourceProviders_0 FixtureInstance;
	FixtureInstance.InjectedSourceReadFailureDoesNotPublish();
}

}
#endif
