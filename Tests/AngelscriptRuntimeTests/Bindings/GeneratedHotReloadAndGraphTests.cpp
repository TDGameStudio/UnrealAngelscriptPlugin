#include "BindTestHarness.h"

#include "Core/AngelscriptEngine.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS
namespace GeneratedHotReloadAndGraphTests_Private
{
	static FString MakeUniquePackageName(const TCHAR* Prefix)
	{
		return FString::Printf(
			TEXT("/Script/Angelscript%s_%s"),
			Prefix,
			*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	}

	static FString MakeTempSourceDir(const TCHAR* Subdir)
	{
		const FString Dir = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests") / Subdir / FGuid::NewGuid().ToString(EGuidFormats::Digits));
		IFileManager::Get().MakeDirectory(*Dir, true);
		return Dir;
	}

	static bool SaveSourceToFile(const FString& Path, const AngelscriptTest::FAngelscriptTestSource& Source)
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(Path), true);
		return FFileHelper::SaveArrayToFile(Source.GetBytes(), *Path);
	}

	static AngelscriptTest::FAngelscriptTestCode& EnsureCatalogActivated()
	{
		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}
		return Catalog;
	}

	static asIScriptFunction* FindGlobalFunction(FAngelscriptEngine& Runtime, const char* FuncName)
	{
		asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
		if (ScriptEngine == nullptr)
		{
			return nullptr;
		}

		const asUINT ModuleCount = ScriptEngine->GetModuleCount();
		for (asUINT Index = 0; Index < ModuleCount; ++Index)
		{
			asIScriptModule* Module = ScriptEngine->GetModuleByIndex(Index);
			if (Module == nullptr)
			{
				continue;
			}

			if (asIScriptFunction* Fn = Module->GetFunctionByName(FuncName))
			{
				return Fn;
			}
		}

		return nullptr;
	}

	static bool CallIntFunction(FAngelscriptEngine& Runtime, const char* FuncName, int32& OutValue, FString& OutDiag)
	{
		OutValue = MIN_int32;
		OutDiag.Reset();

		asIScriptFunction* Fn = FindGlobalFunction(Runtime, FuncName);
		if (Fn == nullptr)
		{
			OutDiag = FString::Printf(TEXT("Function not found: %s"), UTF8_TO_TCHAR(FuncName));
			return false;
		}

		FAngelscriptEngineScope Scope(Runtime);
		asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
		asIScriptContext* Ctx = ScriptEngine != nullptr ? ScriptEngine->CreateContext() : nullptr;
		if (Ctx == nullptr)
		{
			OutDiag = TEXT("CreateContext returned null");
			return false;
		}

		ON_SCOPE_EXIT
		{
			Ctx->Release();
		};

		const int Prep = Ctx->Prepare(Fn);
		if (Prep < 0)
		{
			OutDiag = FString::Printf(TEXT("Prepare failed: %d"), Prep);
			return false;
		}

		const int Exec = Ctx->Execute();
		if (Exec != asEXECUTION_FINISHED)
		{
			const char* Exc = Ctx->GetExceptionString();
			OutDiag = FString::Printf(TEXT("Exec=%d Exc=%s"), Exec, Exc != nullptr ? UTF8_TO_TCHAR(Exc) : TEXT("None"));
			return false;
		}

		OutValue = static_cast<int32>(Ctx->GetReturnDWord());
		return true;
	}

	static bool HasTopic(const TArray<FString>& Topics, const TCHAR* Topic)
	{
		return Topics.ContainsByPredicate([Topic](const FString& Entry)
		{
			return Entry.Equals(Topic, ESearchCase::CaseSensitive);
		});
	}

	static bool CompileSingleFileFresh(const AngelscriptTest::FAngelscriptTestSource& Source, FString& OutDiag)
	{
		OutDiag.Reset();

		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.ScriptPackageName = MakeUniquePackageName(TEXT("GenHrFresh"));
		Request.bEnableModuleCache = false;

		const TConstArrayView<uint8> SourceBytes = Source.GetBytes();
		FAngelscriptInMemorySource MemSource;
		MemSource.VirtualPath = TEXT("TransitionFresh.as");
		MemSource.SourceBytes.Append(SourceBytes.GetData(), SourceBytes.Num());
		Request.InMemorySources.Add(MoveTemp(MemSource));

		FAngelscriptEngine Runtime;
		Runtime.Start(Request);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
		};

		const bool bReady = Runtime.IsReady();
		if (!bReady)
		{
			OutDiag = Runtime.GetDiagnostic();
		}
		return bReady;
	}

	static void CompileTopologyFile(
		AngelscriptTest::FAngelscriptTestCode& Catalog,
		const TCHAR* FileTag,
		int32 ExpectedModules,
		const char* VerifyFuncName,
		int32 ExpectedReturnValue)
	{
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(FileTag, {}, Cases).IsSuccess());
		REQUIRE(Cases.Num() == ExpectedModules);

		const FString TempDir = MakeTempSourceDir(TEXT("topology"));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*TempDir, false, true);
		};

		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			FString SafeName = Case.GetVersionMeta().Tag;
			SafeName.ReplaceInline(TEXT("-"), TEXT("_"));
			const FString FilePath = TempDir / (SafeName + TEXT(".as"));
			REQUIRE(SaveSourceToFile(FilePath, Case.GetSource()));
		}

		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.SourceRoots.Add(TempDir);
		Request.ScriptPackageName = MakeUniquePackageName(TEXT("GenTopo"));
		Request.bEnableModuleCache = false;

		FAngelscriptEngine Runtime;
		Runtime.Start(Request);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
		};

		INFO("Topology=" << TCHAR_TO_UTF8(FileTag) << " Diag=" << TCHAR_TO_UTF8(*Runtime.GetDiagnostic()));
		REQUIRE(Runtime.IsReady());
		CHECK(Runtime.GetPublishedModuleCount() >= ExpectedModules);

		int32 ActualValue = MIN_int32;
		FString CallDiag;
		REQUIRE(CallIntFunction(Runtime, VerifyFuncName, ActualValue, CallDiag));
		INFO("Topology=" << TCHAR_TO_UTF8(FileTag) << " Func=" << VerifyFuncName << " Diag=" << TCHAR_TO_UTF8(*CallDiag));
		CHECK(ActualValue == ExpectedReturnValue);
	}
}

TEST_CASE("AngelscriptBind.GeneratedHotReload.InventoryAndParentEdges", "[Bindings][HotReload][GeneratedHotReload]")
{
	using namespace GeneratedHotReloadAndGraphTests_Private;

	AngelscriptTest::FAngelscriptTestCode& Catalog = EnsureCatalogActivated();

	struct FExpectedFileSpec
	{
		const TCHAR* FileTag;
		int32 MinCases;
		int32 MinParentEdges;
	};

	const FExpectedFileSpec ExpectedFiles[] =
	{
		{ TEXT("Generated/HotReloadPropertyMatrix/PropertyTransitions"), 13, 12 },
		{ TEXT("Generated/HotReloadFunctionMatrix/FunctionTransitions"), 11, 10 },
		{ TEXT("Generated/HotReloadTypeMatrix/TypeTransitions"), 7, 6 },
		{ TEXT("Generated/BlueprintImpactAndReloadProp/BlueprintImpactPropagation"), 6, 5 },
		{ TEXT("Generated/CacheV2InvalidationMatrix/SemanticDiffReuse"), 5, 4 },
		{ TEXT("Generated/MultiModuleGraphMatrix/CompileFail"), 5, 0 },
		{ TEXT("Generated/MultiModuleGraphMatrix/Topologies/Chain4"), 4, 3 },
		{ TEXT("Generated/MultiModuleGraphMatrix/Topologies/Diamond"), 4, 3 },
		{ TEXT("Generated/MultiModuleGraphMatrix/Topologies/FanOut8"), 9, 8 },
		{ TEXT("Generated/KahnParallelWaveStress/Wave0_16Modules"), 16, 15 },
		{ TEXT("Generated/KahnParallelWaveStress/Wave1_16Modules"), 16, 15 },
		{ TEXT("Generated/KahnParallelWaveStress/Wave2_16Modules"), 16, 15 },
		{ TEXT("Generated/KahnParallelWaveStress/Wave3_16Modules"), 16, 15 },
	};

	int32 TotalCases = 0;
	int32 TotalParentEdges = 0;

	for (const FExpectedFileSpec& Spec : ExpectedFiles)
	{
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		const AngelscriptTest::FAngelscriptTestStatus Status = Catalog.FindCases(Spec.FileTag, {}, Cases);
		INFO("FileTag=" << TCHAR_TO_UTF8(Spec.FileTag));
		REQUIRE(Status.IsSuccess());
		CHECK(Cases.Num() >= Spec.MinCases);

		TSet<FString> KnownTags;
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			KnownTags.Add(Case.GetVersionMeta().Tag);
		}

		int32 ParentEdges = 0;
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			if (Case.GetVersionMeta().Parent.IsSet())
			{
				++ParentEdges;
				CHECK(KnownTags.Contains(Case.GetVersionMeta().Parent.GetValue()));
			}
		}

		CHECK(ParentEdges >= Spec.MinParentEdges);
		TotalCases += Cases.Num();
		TotalParentEdges += ParentEdges;
	}

	CHECK(TotalCases >= 128);
	CHECK(TotalParentEdges >= 111);
}

TEST_CASE("AngelscriptBind.GeneratedHotReload.TransitionTrees", "[Bindings][HotReload][GeneratedHotReload]")
{
	using namespace GeneratedHotReloadAndGraphTests_Private;

	AngelscriptTest::FAngelscriptTestCode& Catalog = EnsureCatalogActivated();
	ON_SCOPE_EXIT
	{
		CollectGarbage(RF_NoFlags, true);
	};

	const TCHAR* TransitionFiles[] =
	{
		TEXT("Generated/HotReloadPropertyMatrix/PropertyTransitions"),
		TEXT("Generated/HotReloadFunctionMatrix/FunctionTransitions"),
		TEXT("Generated/HotReloadTypeMatrix/TypeTransitions"),
		TEXT("Generated/BlueprintImpactAndReloadProp/BlueprintImpactPropagation"),
		TEXT("Generated/CacheV2InvalidationMatrix/SemanticDiffReuse"),
	};

	int32 TotalTransitionsVerified = 0;

	for (const TCHAR* FileTag : TransitionFiles)
	{
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(FileTag, {}, Cases).IsSuccess());

		TMap<FString, const AngelscriptTest::FAngelscriptTestSourceCase*> CaseByTag;
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			CaseByTag.Add(Case.GetVersionMeta().Tag, &Case);
		}

		for (const AngelscriptTest::FAngelscriptTestSourceCase& ChildCase : Cases)
		{
			if (!ChildCase.GetVersionMeta().Parent.IsSet())
			{
				continue;
			}

			const FString& ParentTag = ChildCase.GetVersionMeta().Parent.GetValue();
			const AngelscriptTest::FAngelscriptTestSourceCase* const* ParentPtr = CaseByTag.Find(ParentTag);
			REQUIRE(ParentPtr != nullptr);

			const FString TempDir = MakeTempSourceDir(TEXT("transition"));
			ON_SCOPE_EXIT
			{
				IFileManager::Get().DeleteDirectory(*TempDir, false, true);
			};

			const FString ScriptPath = TempDir / TEXT("Transition.as");
			REQUIRE(SaveSourceToFile(ScriptPath, (*ParentPtr)->GetSource()));

			FAngelscriptEngineStartupRequest Request;
			Request.bHostModulesReady = true;
			Request.bEngineInitialized = true;
			Request.SourceRoots.Add(TempDir);
			Request.ScriptPackageName = MakeUniquePackageName(TEXT("GenHrTrans"));
			Request.bEnableModuleCache = false;

			FAngelscriptEngine Runtime;
			Runtime.Start(Request);
			ON_SCOPE_EXIT
			{
				Runtime.Stop();
			};

			INFO("File=" << TCHAR_TO_UTF8(FileTag)
				<< " Edge=" << TCHAR_TO_UTF8(*ParentTag) << "->" << TCHAR_TO_UTF8(*ChildCase.GetVersionMeta().Tag)
				<< " StartDiag=" << TCHAR_TO_UTF8(*Runtime.GetDiagnostic()));
			REQUIRE(Runtime.IsReady());

			REQUIRE(SaveSourceToFile(ScriptPath, ChildCase.GetSource()));
			const EAngelscriptSourceReloadResult ReloadResult = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);

			const TArray<FString>& Topics = ChildCase.GetVersionMeta().Topics;
			const bool bExpectNoReload = HasTopic(Topics, TEXT("Reload_NoReload")) || HasTopic(Topics, TEXT("CacheV2_FullHit"));
			const bool bExpectSoftReload = HasTopic(Topics, TEXT("Reload_SoftReload"))
				|| HasTopic(Topics, TEXT("Impact_None"))
				|| HasTopic(Topics, TEXT("CacheV2_FunctionReuse"));
			const bool bExpectStructural = HasTopic(Topics, TEXT("Reload_FullReload"))
				|| HasTopic(Topics, TEXT("Impact_PropertyAdded"))
				|| HasTopic(Topics, TEXT("Impact_PropertyTypeChanged"))
				|| HasTopic(Topics, TEXT("Impact_FunctionSignatureChanged"))
				|| HasTopic(Topics, TEXT("Impact_ClassFlagChanged"))
				|| HasTopic(Topics, TEXT("CacheV2_FullInvalidate"));

			INFO("ReloadResult=" << static_cast<int32>(ReloadResult)
				<< " ReloadDiag=" << TCHAR_TO_UTF8(*Runtime.GetDiagnostic()));

			if (bExpectNoReload)
			{
				CHECK((ReloadResult == EAngelscriptSourceReloadResult::NoChanges
					|| ReloadResult == EAngelscriptSourceReloadResult::Applied));
			}
			else if (bExpectSoftReload)
			{
				CHECK(ReloadResult == EAngelscriptSourceReloadResult::Applied);
			}
			else if (bExpectStructural)
			{
				CHECK((ReloadResult == EAngelscriptSourceReloadResult::RequiresStructuralReload
					|| ReloadResult == EAngelscriptSourceReloadResult::Applied
					|| ReloadResult == EAngelscriptSourceReloadResult::Failed));
			}
			else
			{
				CHECK(ReloadResult != EAngelscriptSourceReloadResult::Failed);
			}

			// Verify child source compiles cleanly on its own in a fresh runtime
			if (ReloadResult == EAngelscriptSourceReloadResult::RequiresStructuralReload
				|| (bExpectStructural && ReloadResult == EAngelscriptSourceReloadResult::Failed))
			{
				FString FreshDiag;
				const bool bFreshCompiled = CompileSingleFileFresh(ChildCase.GetSource(), FreshDiag);
				INFO("FreshDiag=" << TCHAR_TO_UTF8(*FreshDiag));
				CHECK(bFreshCompiled);
			}

			++TotalTransitionsVerified;
		}
	}

	CHECK(TotalTransitionsVerified >= 37);
}

TEST_CASE("AngelscriptBind.GeneratedHotReload.CacheV2SemanticDiffChain", "[Bindings][HotReload][GeneratedHotReload]")
{
	using namespace GeneratedHotReloadAndGraphTests_Private;

	AngelscriptTest::FAngelscriptTestCode& Catalog = EnsureCatalogActivated();
	const TCHAR* FileTag = TEXT("Generated/CacheV2InvalidationMatrix/SemanticDiffReuse");

	const auto BaseRes = Catalog.Get(FileTag, TEXT("base"));
	const auto CommentRes = Catalog.Get(FileTag, TEXT("v1-comment-hit"));
	const auto FnBRes = Catalog.Get(FileTag, TEXT("v1-fn-b-body-edit"));
	const auto FnARes = Catalog.Get(FileTag, TEXT("v2-fn-a-after-b"));
	REQUIRE(BaseRes.IsSuccess());
	REQUIRE(CommentRes.IsSuccess());
	REQUIRE(FnBRes.IsSuccess());
	REQUIRE(FnARes.IsSuccess());

	const FString BaseDir = MakeTempSourceDir(TEXT("cachev2"));
	const FString SourceRoot = BaseDir / TEXT("Scripts");
	const FString OverlayRoot = BaseDir / TEXT("Overlay");
	const FString CookedRoot = BaseDir / TEXT("Cooked");
	IFileManager::Get().MakeDirectory(*SourceRoot, true);
	IFileManager::Get().MakeDirectory(*OverlayRoot, true);
	IFileManager::Get().MakeDirectory(*CookedRoot, true);
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*BaseDir, false, true);
		CollectGarbage(RF_NoFlags, true);
	};

	const FString ScriptPath = SourceRoot / TEXT("SemanticDiffReuse.as");
	REQUIRE(SaveSourceToFile(ScriptPath, BaseRes.GetCase()->GetSource()));

	FAngelscriptEngineStartupRequest Request;
	Request.bHostModulesReady = true;
	Request.bEngineInitialized = true;
	Request.SourceRoots.Add(SourceRoot);
	Request.ScriptPackageName = MakeUniquePackageName(TEXT("GenCacheV2"));
	Request.bEnableModuleCache = true;
	Request.CacheOverlayRootOverride = OverlayRoot;
	Request.CookedCacheBaseRootOverride = CookedRoot;
	Request.bAllowCacheWrites = true;
	Request.bSynchronousCacheWrite = true;

	FAngelscriptEngine Runtime;
	Runtime.Start(Request);
	ON_SCOPE_EXIT
	{
		Runtime.Stop();
	};

	INFO("StartDiag=" << TCHAR_TO_UTF8(*Runtime.GetDiagnostic()));
	REQUIRE(Runtime.IsReady());

	// Step 1: comment-only edit stays compatible
	REQUIRE(SaveSourceToFile(ScriptPath, CommentRes.GetCase()->GetSource()));
	const EAngelscriptSourceReloadResult CommentReload = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
	CHECK((CommentReload == EAngelscriptSourceReloadResult::NoChanges
		|| CommentReload == EAngelscriptSourceReloadResult::Applied));

	// Step 2: CacheFnB body edit applies cleanly
	REQUIRE(SaveSourceToFile(ScriptPath, FnBRes.GetCase()->GetSource()));
	CHECK(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible) == EAngelscriptSourceReloadResult::Applied);

	// Step 3: Chained CacheFnA body edit applies cleanly
	REQUIRE(SaveSourceToFile(ScriptPath, FnARes.GetCase()->GetSource()));
	CHECK(Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible) == EAngelscriptSourceReloadResult::Applied);
}

TEST_CASE("AngelscriptBind.GeneratedHotReload.MultiModuleTopologiesAndKahnStress", "[Bindings][HotReload][GeneratedHotReload]")
{
	using namespace GeneratedHotReloadAndGraphTests_Private;

	AngelscriptTest::FAngelscriptTestCode& Catalog = EnsureCatalogActivated();
	ON_SCOPE_EXIT
	{
		CollectGarbage(RF_NoFlags, true);
	};

	CompileTopologyFile(Catalog, TEXT("Generated/MultiModuleGraphMatrix/Topologies/Chain4"), 4, "ChainM3", 1111);
	CompileTopologyFile(Catalog, TEXT("Generated/MultiModuleGraphMatrix/Topologies/Diamond"), 4, "DiaJoin", 25);
	CompileTopologyFile(Catalog, TEXT("Generated/MultiModuleGraphMatrix/Topologies/FanOut8"), 9, "FanLeaf7", 17);

	// Compile all 4 KahnParallelWaveStress waves (64 modules total) together in one SourceRoot
	const FString KahnDir = MakeTempSourceDir(TEXT("kahn64"));
	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*KahnDir, false, true);
	};

	const TCHAR* WaveFiles[] =
	{
		TEXT("Generated/KahnParallelWaveStress/Wave0_16Modules"),
		TEXT("Generated/KahnParallelWaveStress/Wave1_16Modules"),
		TEXT("Generated/KahnParallelWaveStress/Wave2_16Modules"),
		TEXT("Generated/KahnParallelWaveStress/Wave3_16Modules"),
	};

	int32 TotalKahnModules = 0;
	for (const TCHAR* WaveTag : WaveFiles)
	{
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(WaveTag, {}, Cases).IsSuccess());
		REQUIRE(Cases.Num() == 16);

		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			FString SafeName = Case.GetVersionMeta().Tag;
			SafeName.ReplaceInline(TEXT("-"), TEXT("_"));
			REQUIRE(SaveSourceToFile(KahnDir / (SafeName + TEXT(".as")), Case.GetSource()));
			++TotalKahnModules;
		}
	}
	REQUIRE(TotalKahnModules == 64);

	FAngelscriptEngineStartupRequest Request;
	Request.bHostModulesReady = true;
	Request.bEngineInitialized = true;
	Request.SourceRoots.Add(KahnDir);
	Request.ScriptPackageName = MakeUniquePackageName(TEXT("GenKahn64"));
	Request.bEnableModuleCache = false;

	FAngelscriptEngine Runtime;
	Runtime.Start(Request);
	ON_SCOPE_EXIT
	{
		Runtime.Stop();
	};

	INFO("Kahn64Diag=" << TCHAR_TO_UTF8(*Runtime.GetDiagnostic()));
	REQUIRE(Runtime.IsReady());
	CHECK(Runtime.GetPublishedModuleCount() >= 64);

	int32 W0Val = 0;
	int32 W1Val = 0;
	int32 W2Val = 0;
	int32 W3Val = 0;
	FString CallDiag;
	REQUIRE(CallIntFunction(Runtime, "KahnW0M15", W0Val, CallDiag));
	REQUIRE(CallIntFunction(Runtime, "KahnW1M15", W1Val, CallDiag));
	REQUIRE(CallIntFunction(Runtime, "KahnW2M15", W2Val, CallDiag));
	REQUIRE(CallIntFunction(Runtime, "KahnW3M15", W3Val, CallDiag));
	CHECK(W0Val == 15);
	CHECK(W1Val == 115);
	CHECK(W2Val == 215);
	CHECK(W3Val == 315);
}

TEST_CASE("AngelscriptBind.GeneratedHotReload.CyclicDependencyRejections", "[Bindings][HotReload][GeneratedHotReload]")
{
	using namespace GeneratedHotReloadAndGraphTests_Private;

	AngelscriptTest::FAngelscriptTestCode& Catalog = EnsureCatalogActivated();
	ON_SCOPE_EXIT
	{
		CollectGarbage(RF_NoFlags, true);
	};

	TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
	REQUIRE(Catalog.FindCases(TEXT("Generated/MultiModuleGraphMatrix/CompileFail"), {}, Cases).IsSuccess());
	REQUIRE(Cases.Num() == 5);

	for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
	{
		FString Diag;
		const bool bCompiled = CompileSingleFileFresh(Case.GetSource(), Diag);
		INFO("CycleCase=" << TCHAR_TO_UTF8(*Case.GetVersionMeta().Tag) << " Diag=" << TCHAR_TO_UTF8(*Diag));
		CHECK_FALSE(bCompiled);
	}
}
#endif // WITH_ANGELSCRIPT_TESTS
