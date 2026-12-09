#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"

#include "Core/AngelscriptEngine.h"
#include "Engine/World.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "Framework/Runner/AngelscriptTestCaseRunner.h"
#include "HAL/PlatformMisc.h"
#include "Misc/Guid.h"
#include "Misc/ScopeExit.h"
#include "Modules/ModuleManager.h"
#include "UObject/GarbageCollection.h"

#include "StartAngelscriptHeaders.h"
#include "AngelscriptInclude.h"
#include "EndAngelscriptHeaders.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AuthoredUnrealGameApiTests_Private
{
	static FString MakeUniquePackageName(const TCHAR* Prefix)
	{
		return FString::Printf(TEXT("/Script/Angelscript%s_%s"),
			Prefix,
			*FGuid::NewGuid().ToString(EGuidFormats::Digits));
	}

	static asIScriptFunction* FindEntryFunction(FAngelscriptEngine& Runtime, const char* EntryName)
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
			if (asIScriptFunction* Fn = Module->GetFunctionByName(EntryName))
			{
				return Fn;
			}
		}
		return nullptr;
	}

	static bool CompileAndRunInWorld(
		const FString& VirtualPath,
		TConstArrayView<uint8> SourceBytes,
		const char* EntryName,
		bool& bOutCompiled,
		bool& bOutFoundEntry,
		int& OutExecStatus,
		int32& OutRetVal,
		FString& OutDiag)
	{
		bOutCompiled = false;
		bOutFoundEntry = false;
		OutExecStatus = -1;
		OutRetVal = -1;
		OutDiag.Reset();

		FAngelscriptEngineStartupRequest Request;
		Request.bHostModulesReady = true;
		Request.bEngineInitialized = true;
		Request.ScriptPackageName = MakeUniquePackageName(TEXT("AuthUnrealGame"));
		Request.bEnableModuleCache = false;

		FAngelscriptInMemorySource MemSource;
		MemSource.VirtualPath = VirtualPath;
		MemSource.SourceBytes.Append(SourceBytes.GetData(), SourceBytes.Num());
		Request.InMemorySources.Add(MoveTemp(MemSource));

		FAngelscriptEngine Runtime;
		Runtime.Start(Request);
		ON_SCOPE_EXIT
		{
			Runtime.Stop();
		};

		bOutCompiled = Runtime.IsReady();
		if (!bOutCompiled)
		{
			OutDiag = Runtime.GetDiagnostic();
			return false;
		}

		asIScriptFunction* EntryFn = FindEntryFunction(Runtime, EntryName);
		if (EntryFn == nullptr)
		{
			OutDiag = FString::Printf(TEXT("Missing entry function '%s'"), UTF8_TO_TCHAR(EntryName));
			return false;
		}
		bOutFoundEntry = true;

		AngelscriptBindTests::FHeadlessGameWorld GameWorld;
		if (!GameWorld.Create(TEXT("ASAuthoredUnrealGameApi")))
		{
			OutDiag = TEXT("Failed to create headless game world");
			return false;
		}
		ON_SCOPE_EXIT
		{
			GameWorld.Shutdown();
		};
		GameWorld.BeginPlay();

		FAngelscriptEngineScope Scope(Runtime, GameWorld.GetWorld());
		asIScriptEngine* ScriptEngine = Runtime.GetScriptEngine();
		asIScriptContext* Ctx = ScriptEngine ? ScriptEngine->CreateContext() : nullptr;
		if (Ctx == nullptr)
		{
			OutDiag = TEXT("CreateContext returned null");
			return false;
		}
		ON_SCOPE_EXIT { Ctx->Release(); };

		const int Prep = Ctx->Prepare(EntryFn);
		if (Prep < 0)
		{
			OutDiag = FString::Printf(TEXT("Prepare failed: %d"), Prep);
			return false;
		}

		if (EntryFn->GetParamCount() == 1)
		{
			Ctx->SetArgObject(0, GameWorld.GetWorld());
		}

		OutExecStatus = Ctx->Execute();
		if (OutExecStatus == asEXECUTION_FINISHED)
		{
			OutRetVal = static_cast<int32>(Ctx->GetReturnDWord());
		}
		else if (OutExecStatus == asEXECUTION_EXCEPTION)
		{
			const char* Exc = Ctx->GetExceptionString();
			OutDiag = Exc ? UTF8_TO_TCHAR(Exc) : TEXT("ScriptException");
		}
		return true;
	}
}

TEST_CASE("AngelscriptGame.AuthoredUnrealApi.Inventory", "[Game][AuthoredUnrealApi]")
{
	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}

	static const TCHAR* RuntimeModulesToEnsureLoaded[] = {
		TEXT("MovieScene"),
		TEXT("MovieSceneTracks"),
		TEXT("LevelSequence"),
		TEXT("CinematicCamera"),
		TEXT("AnimGraphRuntime"),
		TEXT("AudioMixer"),
		TEXT("MediaAssets"),
		TEXT("UMG"),
		TEXT("AIModule"),
		TEXT("NavigationSystem"),
		TEXT("EnhancedInput"),
		TEXT("FieldSystemEngine"),
		TEXT("GeometryCollectionEngine"),
	};
	for (const TCHAR* ModuleName : RuntimeModulesToEnsureLoaded)
	{
		if (FModuleManager::Get().ModuleExists(ModuleName) && !FModuleManager::Get().IsModuleLoaded(ModuleName))
		{
			FModuleManager::Get().LoadModule(ModuleName);
		}
	}

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
	REQUIRE(Catalog.FindFiles({ TEXT("Unreal"), TEXT("UnrealApiGame") }, Files).IsSuccess());
	CHECK(Files.Num() > 0);
}

TEST_CASE("AngelscriptGame.AuthoredUnrealApi.ExecutePositiveSuites", "[Game][AuthoredUnrealApi]")
{
	using namespace AuthoredUnrealGameApiTests_Private;

	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		Catalog.ActivateRegistrations();
	}

	static const TCHAR* RuntimeModulesToEnsureLoaded[] = {
		TEXT("MovieScene"),
		TEXT("MovieSceneTracks"),
		TEXT("LevelSequence"),
		TEXT("CinematicCamera"),
		TEXT("AnimGraphRuntime"),
		TEXT("AudioMixer"),
		TEXT("MediaAssets"),
		TEXT("UMG"),
		TEXT("AIModule"),
		TEXT("NavigationSystem"),
		TEXT("EnhancedInput"),
		TEXT("FieldSystemEngine"),
		TEXT("GeometryCollectionEngine"),
	};
	for (const TCHAR* ModuleName : RuntimeModulesToEnsureLoaded)
	{
		if (FModuleManager::Get().ModuleExists(ModuleName) && !FModuleManager::Get().IsModuleLoaded(ModuleName))
		{
			FModuleManager::Get().LoadModule(ModuleName);
		}
	}

	TArray<AngelscriptTest::FAngelscriptTestFileMeta> Files;
	REQUIRE(Catalog.FindFiles({ TEXT("Unreal"), TEXT("UnrealApiGame") }, Files).IsSuccess());
	REQUIRE(Files.Num() > 0);

	ON_SCOPE_EXIT
	{
		CollectGarbage(RF_NoFlags, true);
	};

	const FString FileFilter = FPlatformMisc::GetEnvironmentVariable(TEXT("ANGELSCRIPT_AUTHORED_FILTER"));
	int32 ExecutedPositiveCases = 0;
	for (const AngelscriptTest::FAngelscriptTestFileMeta& FileMeta : Files)
	{
		if (!FileFilter.IsEmpty() && !FileMeta.Tag.Contains(FileFilter))
		{
			continue;
		}
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.FindCases(FileMeta.Tag, {}, Cases).IsSuccess());

		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			const TArray<FString>& Topics = Case.GetVersionMeta().Topics;
			if (Topics.Contains(TEXT("CompileFail")) || Topics.Contains(TEXT("RuntimeFail")))
			{
				continue;
			}

			bool bCompiled = false;
			bool bFoundEntry = false;
			int ExecStatus = -1;
			int32 RetVal = -1;
			FString Diag;
			const AngelscriptTest::FAngelscriptTestSource CaseSource = Case.GetSource();
			const FString VirtualPath = FString::Printf(TEXT("%s__%s.as"), *FileMeta.Tag, *Case.GetVersionMeta().Tag);
			CompileAndRunInWorld(VirtualPath, CaseSource.GetBytes(), "VerifyGroup", bCompiled, bFoundEntry, ExecStatus, RetVal, Diag);

			INFO(TCHAR_TO_UTF8(*FString::Printf(TEXT("File=%s Case=%s Diag=%s"), *FileMeta.Tag, *Case.GetVersionMeta().Tag, *Diag)));
			CHECK(bCompiled);
			CHECK(bFoundEntry);
			CHECK(ExecStatus == asEXECUTION_FINISHED);
			CHECK(RetVal == 0);
			++ExecutedPositiveCases;
		}

		CollectGarbage(RF_NoFlags, true);
	}

	CHECK(ExecutedPositiveCases > 0);
}

TEST_CASE("Authored.Unreal.QueryCases.CatalogCoverage", "[Authored][Unreal][Catalog]")
{
	AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
	if (!Catalog.IsActivated())
	{
		REQUIRE(Catalog.ActivateRegistrations().IsSuccess());
	}

	TArray<AngelscriptTest::FAngelscriptTestSourceCase> CoreStructCases;
	AngelscriptTest::FAngelscriptTestCaseQuery CoreQuery;
	CoreQuery.RequiredTopics = { TEXT("Unreal"), TEXT("CoreStructs"), TEXT("GameHost") };
	REQUIRE(Catalog.QueryCases(CoreQuery, CoreStructCases).IsSuccess());
	CHECK(CoreStructCases.Num() > 0);

	TArray<AngelscriptTest::FAngelscriptTestSourceCase> CoreJitCases;
	AngelscriptTest::FAngelscriptTestCaseQuery CoreJitQuery;
	CoreJitQuery.RequiredTopics = { TEXT("Unreal"), TEXT("CoreStructs"), TEXT("GameHost"), TEXT("JIT") };
	CoreJitQuery.ExcludedTopics = { TEXT("CompileFail"), TEXT("RuntimeFail") };
	REQUIRE(Catalog.QueryCases(CoreJitQuery, CoreJitCases).IsSuccess());
	CHECK(CoreJitCases.Num() > 0);

	TArray<AngelscriptTest::FAngelscriptTestSourceCase> UnrealAllCases;
	AngelscriptTest::FAngelscriptTestCaseQuery AllQuery;
	AllQuery.RequiredTopics = { TEXT("Unreal"), TEXT("GameHost") };
	REQUIRE(Catalog.QueryCases(AllQuery, UnrealAllCases).IsSuccess());
	CHECK(UnrealAllCases.Num() > CoreStructCases.Num());
}

TEST_CASE("Authored.Unreal.CoreStructs.CompileFail", "[Authored][Unreal][CoreStructs][CompileFail]")
{
	AngelscriptTest::FAngelscriptTestCaseQuery Query;
	Query.RequiredTopics = { TEXT("Unreal"), TEXT("CoreStructs"), TEXT("GameHost"), TEXT("CompileFail") };

	AngelscriptTest::Runner::FHostConfig Host;
	Host.PackagePrefix = TEXT("UnrealCoreCFail");
	const AngelscriptTest::Runner::FSuiteRunReport Report = AngelscriptTest::Runner::RunCompileFailEach(Query, Host);
	INFO(TCHAR_TO_UTF8(*Report.BatchDiagnostic));
	REQUIRE(Report.bQuerySucceeded);
	CHECK(Report.Results.Num() > 0);
	for (const AngelscriptTest::Runner::FCaseRunResult& Res : Report.Results)
	{
		INFO(TCHAR_TO_UTF8(*FString::Printf(TEXT("[%s] %s"), *Res.CaseId, *Res.Diagnostic)));
		CHECK(Res.bPassed);
	}
}
#endif // WITH_ANGELSCRIPT_TESTS
