#include "BindTestHarness.h"

#include "Core/AngelscriptEngine.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "Framework/Runner/AngelscriptTestCaseRunner.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AuthoredHotReloadTests_Private
{
	using namespace AngelscriptTest;
	using namespace AngelscriptTest::Runner;

	static FString MakeTempHotReloadDir(const TCHAR* Subdir)
	{
		const FString RelDir = FPaths::ProjectSavedDir() / TEXT("AgentTemp/authored-hotreload-tests") / Subdir / FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString Dir = FPaths::ConvertRelativePathToFull(RelDir);
		IFileManager::Get().MakeDirectory(*Dir, true);
		return Dir;
	}

	static bool SaveSourceToDisk(const FString& FilePath, const FAngelscriptTestSource& Source)
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), true);
		return FFileHelper::SaveArrayToFile(Source.GetBytes(), *FilePath);
	}

	static bool StartFreshRuntimeForFile(const FString& TempDir, const FString& PackagePrefix, FAngelscriptEngine& OutRuntime)
	{
		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.SourceRoots.Add(TempDir);
		Request.ScriptPackageName = MakeUniquePackageName(PackagePrefix);
		Request.bEnableModuleCache = false;
		OutRuntime.Start(Request);
		return OutRuntime.IsReady();
	}

	struct FReloadLeafTarget
	{
		FString FileTag;
		FString LeafVersionTag;
	};

	static void CollectLeafTargets(const TArray<FAngelscriptTestSourceCase>& Cases, TArray<FReloadLeafTarget>& OutLeaves)
	{
		OutLeaves.Reset();

		// Group cases by file tag so parent-of relationships stay scoped per file
		TMap<FString, TArray<const FAngelscriptTestSourceCase*>> CasesByFile;
		for (const FAngelscriptTestSourceCase& Case : Cases)
		{
			CasesByFile.FindOrAdd(Case.GetFileMeta().Tag).Add(&Case);
		}

		for (const TPair<FString, TArray<const FAngelscriptTestSourceCase*>>& Entry : CasesByFile)
		{
			TSet<FString> ReferencedParents;
			for (const FAngelscriptTestSourceCase* Case : Entry.Value)
			{
				if (Case->GetVersionMeta().Parent.IsSet())
				{
					ReferencedParents.Add(Case->GetVersionMeta().Parent.GetValue());
				}
			}

			for (const FAngelscriptTestSourceCase* Case : Entry.Value)
			{
				const FString& VersionTag = Case->GetVersionMeta().Tag;
				if (Case->GetVersionMeta().Parent.IsSet() && !ReferencedParents.Contains(VersionTag))
				{
					OutLeaves.Add({Entry.Key, VersionTag});
				}
			}
		}
	}
}

TEST_CASE("Authored.HotReload.TopologyAndParentChains", "[Authored][HotReload][Topology]")
{
	using namespace AuthoredHotReloadTests_Private;

	FString ActivationError;
	INFO(TCHAR_TO_UTF8(*ActivationError));
	REQUIRE(EnsureCatalogActivated(ActivationError));

	FAngelscriptTestCaseQuery Query;
	Query.RequiredTopics = {TEXT("HotReload"), TEXT("GameTest")};
	Query.FileTagPrefix = TEXT("HotReload/");

	TArray<FAngelscriptTestSourceCase> Cases;
	REQUIRE(FAngelscriptTestCode::GetInstance().QueryCases(Query, Cases).IsSuccess());
	REQUIRE(!Cases.IsEmpty());

	int32 VerifiedChains = 0;
	for (const FAngelscriptTestSourceCase& Case : Cases)
	{
		if (!Case.GetVersionMeta().Parent.IsSet())
		{
			continue;
		}

		const FString& FileTag = Case.GetFileMeta().Tag;
		const FString& LeafTag = Case.GetVersionMeta().Tag;

		TArray<FAngelscriptTestSourceCase> Chain;
		const FAngelscriptTestStatus ChainStatus = FAngelscriptTestCode::GetInstance().GetReloadChain(FileTag, LeafTag, Chain);
		INFO("File=" << TCHAR_TO_UTF8(*FileTag) << " Leaf=" << TCHAR_TO_UTF8(*LeafTag));
		REQUIRE(ChainStatus.IsSuccess());
		REQUIRE(Chain.Num() >= 2);
		CHECK_FALSE(Chain[0].GetVersionMeta().Parent.IsSet());
		CHECK(Chain.Last().GetVersionMeta().Tag == LeafTag);

		for (int32 StepIdx = 1; StepIdx < Chain.Num(); ++StepIdx)
		{
			REQUIRE(Chain[StepIdx].GetVersionMeta().Parent.IsSet());
			CHECK(Chain[StepIdx].GetVersionMeta().Parent.GetValue() == Chain[StepIdx - 1].GetVersionMeta().Tag);
		}

		++VerifiedChains;
	}

	CHECK(VerifiedChains > 0);
}

TEST_CASE("Authored.HotReload.PositiveChains", "[Authored][HotReload][Positive]")
{
	using namespace AuthoredHotReloadTests_Private;

	FString ActivationError;
	INFO(TCHAR_TO_UTF8(*ActivationError));
	REQUIRE(EnsureCatalogActivated(ActivationError));

	ON_SCOPE_EXIT
	{
		CollectGarbage(RF_NoFlags, true);
	};

	FAngelscriptTestCaseQuery Query;
	Query.RequiredTopics = {TEXT("HotReload"), TEXT("GameTest")};
	Query.ExcludedTopics = {TEXT("CompileFail"), TEXT("RuntimeFail"), TEXT("MultiModule")};
	Query.FileTagPrefix = TEXT("HotReload/");

	TArray<FAngelscriptTestSourceCase> Cases;
	REQUIRE(FAngelscriptTestCode::GetInstance().QueryCases(Query, Cases).IsSuccess());
	REQUIRE(!Cases.IsEmpty());

	TArray<FReloadLeafTarget> Leaves;
	CollectLeafTargets(Cases, Leaves);
	REQUIRE(!Leaves.IsEmpty());

	int32 TotalTransitions = 0;
	for (const FReloadLeafTarget& Leaf : Leaves)
	{
		TArray<FAngelscriptTestSourceCase> Chain;
		REQUIRE(FAngelscriptTestCode::GetInstance().GetReloadChain(Leaf.FileTag, Leaf.LeafVersionTag, Chain).IsSuccess());
		REQUIRE(Chain.Num() >= 2);

		const FString TempDir = MakeTempHotReloadDir(TEXT("positive"));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*TempDir, false, true);
		};

		const FString ScriptPath = TempDir / TEXT("HotReloadTarget.as");
		REQUIRE(SaveSourceToDisk(ScriptPath, Chain[0].GetSource()));

		TUniquePtr<FAngelscriptEngine> Runtime = MakeUnique<FAngelscriptEngine>();
		const bool bRootReady = StartFreshRuntimeForFile(TempDir, TEXT("AuthHR"), *Runtime);
		ON_SCOPE_EXIT
		{
			if (Runtime.IsValid())
			{
				Runtime->Stop();
			}
		};

		INFO("File=" << TCHAR_TO_UTF8(*Leaf.FileTag) << " Root=" << TCHAR_TO_UTF8(*Chain[0].GetVersionMeta().Tag) << " Diag=" << TCHAR_TO_UTF8(*Runtime->GetDiagnostic()));
		REQUIRE(bRootReady);

		for (int32 StepIdx = 1; StepIdx < Chain.Num(); ++StepIdx)
		{
			REQUIRE(SaveSourceToDisk(ScriptPath, Chain[StepIdx].GetSource()));
			const EAngelscriptSourceReloadResult ReloadResult = Runtime->ReloadSources(EAngelscriptSourceReloadMode::Compatible);

			const FString EdgeInfo = FString::Printf(
				TEXT("File=%s Edge=%s->%s ReloadResult=%d Diag=%s"),
				*Leaf.FileTag,
				*Chain[StepIdx - 1].GetVersionMeta().Tag,
				*Chain[StepIdx].GetVersionMeta().Tag,
				static_cast<int32>(ReloadResult),
				*Runtime->GetDiagnostic());
			INFO(TCHAR_TO_UTF8(*EdgeInfo));
			CHECK(ReloadResult != EAngelscriptSourceReloadResult::Failed);

			// Structural reloads require a fresh runtime; verify the new version compiles cleanly and continue the chain from it
			if (ReloadResult == EAngelscriptSourceReloadResult::RequiresStructuralReload)
			{
				Runtime->Stop();
				Runtime = MakeUnique<FAngelscriptEngine>();
				const bool bFreshReady = StartFreshRuntimeForFile(TempDir, TEXT("AuthHRFresh"), *Runtime);
				INFO("FreshDiag=" << TCHAR_TO_UTF8(*Runtime->GetDiagnostic()));
				CHECK(bFreshReady);
				if (!bFreshReady)
				{
					break;
				}
			}

			++TotalTransitions;
		}
	}

	CHECK(TotalTransitions > 0);
}

TEST_CASE("Authored.HotReload.CompileFailChains", "[Authored][HotReload][CompileFail]")
{
	using namespace AuthoredHotReloadTests_Private;

	FString ActivationError;
	INFO(TCHAR_TO_UTF8(*ActivationError));
	REQUIRE(EnsureCatalogActivated(ActivationError));

	ON_SCOPE_EXIT
	{
		CollectGarbage(RF_NoFlags, true);
	};

	FAngelscriptTestCaseQuery Query;
	Query.RequiredTopics = {TEXT("HotReload"), TEXT("GameTest"), TEXT("CompileFail")};
	Query.FileTagPrefix = TEXT("HotReload/");

	TArray<FAngelscriptTestSourceCase> Cases;
	REQUIRE(FAngelscriptTestCode::GetInstance().QueryCases(Query, Cases).IsSuccess());
	REQUIRE(!Cases.IsEmpty());

	for (const FAngelscriptTestSourceCase& BrokenCase : Cases)
	{
		const FString& FileTag = BrokenCase.GetFileMeta().Tag;
		const FString& BrokenTag = BrokenCase.GetVersionMeta().Tag;

		TArray<FAngelscriptTestSourceCase> Chain;
		REQUIRE(FAngelscriptTestCode::GetInstance().GetReloadChain(FileTag, BrokenTag, Chain).IsSuccess());
		REQUIRE(Chain.Num() >= 2);

		const FString TempDir = MakeTempHotReloadDir(TEXT("compilefail"));
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*TempDir, false, true);
		};

		const FString ScriptPath = TempDir / TEXT("HotReloadTarget.as");
		REQUIRE(SaveSourceToDisk(ScriptPath, Chain[0].GetSource()));

		FAngelscriptEngine Runtime;
		const bool bRootReady = StartFreshRuntimeForFile(TempDir, TEXT("AuthHRCFail"), Runtime);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
		};

		INFO("File=" << TCHAR_TO_UTF8(*FileTag) << " RootDiag=" << TCHAR_TO_UTF8(*Runtime.GetDiagnostic()));
		REQUIRE(bRootReady);

		REQUIRE(SaveSourceToDisk(ScriptPath, Chain.Last().GetSource()));
		const EAngelscriptSourceReloadResult ReloadResult = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
		const FString Diag = Runtime.GetDiagnostic();
		const FString FailInfo = FString::Printf(TEXT("File=%s Broken=%s ReloadResult=%d Diag=%s"), *FileTag, *BrokenTag, static_cast<int32>(ReloadResult), *Diag);
		INFO(TCHAR_TO_UTF8(*FailInfo));
		CHECK(ReloadResult == EAngelscriptSourceReloadResult::Failed);
	}
}
#endif // WITH_ANGELSCRIPT_TESTS
