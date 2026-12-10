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
	CoreQuery.RequiredTopics = { TEXT("Unreal"), TEXT("CoreStructs"), TEXT("GameTest") };
	REQUIRE(Catalog.QueryCases(CoreQuery, CoreStructCases).IsSuccess());
	CHECK(CoreStructCases.Num() > 0);

	TArray<AngelscriptTest::FAngelscriptTestSourceCase> CoreJitCases;
	AngelscriptTest::FAngelscriptTestCaseQuery CoreJitQuery;
	CoreJitQuery.RequiredTopics = { TEXT("Unreal"), TEXT("CoreStructs"), TEXT("GameTest"), TEXT("JIT") };
	CoreJitQuery.ExcludedTopics = { TEXT("CompileFail"), TEXT("RuntimeFail") };
	REQUIRE(Catalog.QueryCases(CoreJitQuery, CoreJitCases).IsSuccess());
	CHECK(CoreJitCases.Num() > 0);

	TArray<AngelscriptTest::FAngelscriptTestSourceCase> UnrealAllCases;
	AngelscriptTest::FAngelscriptTestCaseQuery AllQuery;
	AllQuery.RequiredTopics = { TEXT("Unreal"), TEXT("GameTest") };
	REQUIRE(Catalog.QueryCases(AllQuery, UnrealAllCases).IsSuccess());
	CHECK(UnrealAllCases.Num() > CoreStructCases.Num());
}

TEST_CASE("Authored.Unreal.CoreStructs.CompileFail", "[Authored][Unreal][CoreStructs][CompileFail]")
{
	AngelscriptTest::FAngelscriptTestCaseQuery Query;
	Query.RequiredTopics = { TEXT("Unreal"), TEXT("CoreStructs"), TEXT("GameTest"), TEXT("CompileFail") };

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

namespace AuthoredUnrealCoreStructs_Private
{
	static void RunCoreStructsFamily(const TCHAR* FamilyTopic)
	{
		AngelscriptTest::FAngelscriptTestCaseQuery Query;
		Query.RequiredTopics = { TEXT("Unreal"), TEXT("CoreStructs"), FString(FamilyTopic), TEXT("GameTest") };
		Query.ExcludedTopics = { TEXT("CompileFail"), TEXT("RuntimeFail"), TEXT("Deferred"), TEXT("ManualOnly") };

		AngelscriptTest::Runner::FHostConfig Host;
		Host.PackagePrefix = FString::Printf(TEXT("UnrealCore_%s"), FamilyTopic);
		const AngelscriptTest::Runner::FSuiteRunReport Report = AngelscriptTest::Runner::RunPositiveBatch(Query, Host);
		INFO(TCHAR_TO_UTF8(*Report.BatchDiagnostic));
		REQUIRE(Report.bQuerySucceeded);
		REQUIRE(Report.bBatchCompiled);
		CHECK(Report.Results.Num() > 0);
		for (const AngelscriptTest::Runner::FCaseRunResult& Res : Report.Results)
		{
			INFO(TCHAR_TO_UTF8(*FString::Printf(TEXT("[%s] %s"), *Res.CaseId, *Res.Diagnostic)));
			CHECK(Res.bPassed);
		}
	}
}

#define REGISTER_CORE_STRUCTS_FAMILY(FamilyName) \
	TEST_CASE("Authored.Unreal.CoreStructs." #FamilyName, "[Authored][Unreal][CoreStructs][" #FamilyName "]") \
	{ \
		AuthoredUnrealCoreStructs_Private::RunCoreStructsFamily(TEXT(#FamilyName)); \
	}

REGISTER_CORE_STRUCTS_FAMILY(Vectors)
REGISTER_CORE_STRUCTS_FAMILY(RotatorsAndQuats)
REGISTER_CORE_STRUCTS_FAMILY(TransformsAndMatrices)
REGISTER_CORE_STRUCTS_FAMILY(Geometry)
REGISTER_CORE_STRUCTS_FAMILY(Colors)
REGISTER_CORE_STRUCTS_FAMILY(MathAndPrimitives)
REGISTER_CORE_STRUCTS_FAMILY(StringsAndFormatting)
REGISTER_CORE_STRUCTS_FAMILY(TimeAndGuid)
REGISTER_CORE_STRUCTS_FAMILY(PlatformAndIO)

#undef REGISTER_CORE_STRUCTS_FAMILY

TEST_CASE("Authored.Unreal.CoreStructs.JIT", "[Authored][Unreal][CoreStructs][JIT]")
{
	AngelscriptTest::FAngelscriptTestCaseQuery Query;
	Query.RequiredTopics = { TEXT("Unreal"), TEXT("CoreStructs"), TEXT("GameTest"), TEXT("JIT") };
	Query.ExcludedTopics = { TEXT("CompileFail"), TEXT("RuntimeFail"), TEXT("Deferred"), TEXT("ManualOnly") };

	AngelscriptTest::Runner::FHostConfig Host;
	Host.PackagePrefix = TEXT("UnrealCore_JIT");
	const AngelscriptTest::Runner::FSuiteRunReport Report = AngelscriptTest::Runner::RunPositiveBatch(Query, Host);
	INFO(TCHAR_TO_UTF8(*Report.BatchDiagnostic));
	REQUIRE(Report.bQuerySucceeded);
	REQUIRE(Report.bBatchCompiled);
	CHECK(Report.Results.Num() > 0);
	for (const AngelscriptTest::Runner::FCaseRunResult& Res : Report.Results)
	{
		INFO(TCHAR_TO_UTF8(*FString::Printf(TEXT("[%s] %s"), *Res.CaseId, *Res.Diagnostic)));
		CHECK(Res.bPassed);
	}
}

TEST_CASE("Authored.Unreal.RoundTrip", "[Authored][Unreal][RoundTrip]")
{
	AngelscriptTest::FAngelscriptTestCaseQuery Query;
	Query.RequiredTopics = { TEXT("Unreal"), TEXT("RoundTrip"), TEXT("GameTest") };
	Query.ExcludedTopics = { TEXT("CompileFail"), TEXT("RuntimeFail"), TEXT("Deferred"), TEXT("ManualOnly") };

	AngelscriptTest::Runner::FHostConfig Host;
	Host.PackagePrefix = TEXT("UnrealRoundTrip");
	const AngelscriptTest::Runner::FSuiteRunReport Report = AngelscriptTest::Runner::RunPositiveBatch(Query, Host);
	INFO(TCHAR_TO_UTF8(*Report.BatchDiagnostic));
	REQUIRE(Report.bQuerySucceeded);
	REQUIRE(Report.bBatchCompiled);
	CHECK(Report.Results.Num() > 0);
	for (const AngelscriptTest::Runner::FCaseRunResult& Res : Report.Results)
	{
		INFO(TCHAR_TO_UTF8(*FString::Printf(TEXT("[%s] %s"), *Res.CaseId, *Res.Diagnostic)));
		CHECK(Res.bPassed);
	}
}

namespace AuthoredUnrealNonCore_Private
{
	static void RunNonCoreSubdirPositive(const TCHAR* SubdirTopic)
	{
		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			REQUIRE(Catalog.ActivateRegistrations().IsSuccess());
		}

		const FString Expr = FString::Printf(
			TEXT("Unreal && %s && GameTest && !CoreStructs && !RoundTrip && !UnrealApiBind && !BeginPlay && !CompileFail && !RuntimeFail && !Deferred && !ManualOnly"),
			SubdirTopic);
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> Cases;
		REQUIRE(Catalog.QueryCasesByExpression(Expr, Cases).IsSuccess());
		if (Cases.IsEmpty())
		{
			return;
		}

		AngelscriptTest::Runner::FHostConfig Host;
		Host.PackagePrefix = FString::Printf(TEXT("UnrealNC_%s"), SubdirTopic);
		AngelscriptTest::Runner::FSuiteRunReport Report;
		Report.bQuerySucceeded = true;
		Report.bBatchCompiled = true;
		Report.Results.Reserve(Cases.Num());

		// Separate cases that declare duplicate class/struct names into isolated engines.
		TSet<FString> SeenTypeNames;
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> SharedCases;
		TArray<AngelscriptTest::FAngelscriptTestSourceCase> IsolatedCases;
		for (const AngelscriptTest::FAngelscriptTestSourceCase& Case : Cases)
		{
			bool bNeedsIso = AngelscriptTest::Runner::CaseHasTopic(Case, TEXT("IsolatedEngine"));
			TArray<FString> DeclaredTypes;
			if (!bNeedsIso)
			{
				const AngelscriptTest::FAngelscriptTestSource Src = Case.GetSource();
				const FUTF8ToTCHAR Utf8(reinterpret_cast<const ANSICHAR*>(Src.GetBytes().GetData()), Src.GetBytes().Num());
				const FString Text(Utf8.Length(), Utf8.Get());
				TArray<FString> Lines;
				Text.ParseIntoArrayLines(Lines, true);
				for (FString Line : Lines)
				{
					Line.TrimStartAndEndInline();
					FString Rest;
					if (Line.StartsWith(TEXT("class ")) || Line.StartsWith(TEXT("struct ")) || Line.StartsWith(TEXT("enum ")))
					{
						int32 SpaceIdx = INDEX_NONE;
						if (Line.FindChar(TEXT(' '), SpaceIdx))
						{
							Rest = Line.Mid(SpaceIdx + 1).TrimStart();
							int32 NameEnd = 0;
							while (NameEnd < Rest.Len() && (FChar::IsAlnum(Rest[NameEnd]) || Rest[NameEnd] == TEXT('_')))
							{
								++NameEnd;
							}
							if (NameEnd > 0)
							{
								const FString TypeName = Rest.Left(NameEnd);
								if (SeenTypeNames.Contains(TypeName))
								{
									bNeedsIso = true;
									break;
								}
								DeclaredTypes.Add(TypeName);
							}
						}
					}
				}
			}
			if (bNeedsIso)
			{
				IsolatedCases.Add(Case);
			}
			else
			{
				for (const FString& T : DeclaredTypes)
				{
					SeenTypeNames.Add(T);
				}
				SharedCases.Add(Case);
			}
		}

		constexpr int32 MaxSharedBatchSize = 16;
		for (int32 Offset = 0; Offset < SharedCases.Num(); Offset += MaxSharedBatchSize)
		{
			const int32 Count = FMath::Min(MaxSharedBatchSize, SharedCases.Num() - Offset);
			const TConstArrayView<AngelscriptTest::FAngelscriptTestSourceCase> Chunk(SharedCases.GetData() + Offset, Count);
			AngelscriptTest::Runner::RunPositiveEngineGroup(Chunk, Host, FString::Printf(TEXT("_Pos%d"), Offset / MaxSharedBatchSize), Report);
		}
		for (int32 IsoIdx = 0; IsoIdx < IsolatedCases.Num(); ++IsoIdx)
		{
			TArray<AngelscriptTest::FAngelscriptTestSourceCase> Single;
			Single.Add(IsolatedCases[IsoIdx]);
			AngelscriptTest::Runner::RunPositiveEngineGroup(Single, Host, FString::Printf(TEXT("_Iso%d"), IsoIdx), Report);
		}
		INFO(TCHAR_TO_UTF8(*Report.BatchDiagnostic));
		REQUIRE(Report.bBatchCompiled);
		for (const AngelscriptTest::Runner::FCaseRunResult& Res : Report.Results)
		{
			INFO(TCHAR_TO_UTF8(*FString::Printf(TEXT("[%s] %s"), *Res.CaseId, *Res.Diagnostic)));
			CHECK(Res.bPassed);
		}
	}
}

#define REGISTER_NONCORE_UNREAL_SUBDIR(SubdirName) \
	TEST_CASE("Authored.Unreal.NonCore." #SubdirName, "[Authored][Unreal][NonCore][Positive][" #SubdirName "]") \
	{ \
		AuthoredUnrealNonCore_Private::RunNonCoreSubdirPositive(TEXT(#SubdirName)); \
	}

REGISTER_NONCORE_UNREAL_SUBDIR(Assets)
REGISTER_NONCORE_UNREAL_SUBDIR(Bindings)
REGISTER_NONCORE_UNREAL_SUBDIR(CoreUObject)
REGISTER_NONCORE_UNREAL_SUBDIR(Definitions)
REGISTER_NONCORE_UNREAL_SUBDIR(Features)
REGISTER_NONCORE_UNREAL_SUBDIR(GameFramework)
REGISTER_NONCORE_UNREAL_SUBDIR(Gameplay)
REGISTER_NONCORE_UNREAL_SUBDIR(Input)
REGISTER_NONCORE_UNREAL_SUBDIR(Kismet)
REGISTER_NONCORE_UNREAL_SUBDIR(Movement)
REGISTER_NONCORE_UNREAL_SUBDIR(Physics)
REGISTER_NONCORE_UNREAL_SUBDIR(Subsystems)
REGISTER_NONCORE_UNREAL_SUBDIR(SystemAndUtilities)
REGISTER_NONCORE_UNREAL_SUBDIR(UMG)
REGISTER_NONCORE_UNREAL_SUBDIR(World)

#undef REGISTER_NONCORE_UNREAL_SUBDIR

TEST_CASE("Authored.Unreal.NonCore.CompileFail", "[Authored][Unreal][NonCore][CompileFail]")
{
	AngelscriptTest::FAngelscriptTestCaseQuery Query;
	Query.RequiredTopics = { TEXT("Unreal"), TEXT("GameTest"), TEXT("CompileFail") };
	Query.ExcludedTopics = { TEXT("CoreStructs"), TEXT("Deferred"), TEXT("ManualOnly") };

	AngelscriptTest::Runner::FHostConfig Host;
	Host.PackagePrefix = TEXT("UnrealNonCoreCFail");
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

TEST_CASE("Authored.Unreal.NonCore.RuntimeFail", "[Authored][Unreal][NonCore][RuntimeFail]")
{
	AngelscriptTest::FAngelscriptTestCaseQuery Query;
	Query.RequiredTopics = { TEXT("Unreal"), TEXT("GameTest"), TEXT("RuntimeFail") };
	Query.ExcludedTopics = { TEXT("CoreStructs"), TEXT("Deferred"), TEXT("ManualOnly") };

	AngelscriptTest::Runner::FHostConfig Host;
	Host.PackagePrefix = TEXT("UnrealNonCoreRFail");
	const AngelscriptTest::Runner::FSuiteRunReport Report = AngelscriptTest::Runner::RunRuntimeFailBatch(Query, Host);
	INFO(TCHAR_TO_UTF8(*Report.BatchDiagnostic));
	REQUIRE(Report.bQuerySucceeded);
	REQUIRE(Report.bBatchCompiled);
	CHECK(Report.Results.Num() > 0);
	for (const AngelscriptTest::Runner::FCaseRunResult& Res : Report.Results)
	{
		INFO(TCHAR_TO_UTF8(*FString::Printf(TEXT("[%s] %s"), *Res.CaseId, *Res.Diagnostic)));
		CHECK(Res.bPassed);
	}
}

TEST_CASE("Authored.Unreal.BeginPlay.PropertyExpectSelfTest", "[Authored][Unreal][BeginPlay]")
{
	AngelscriptBindTests::FHeadlessGameWorld HeadlessWorld;
	REQUIRE(HeadlessWorld.Create(TEXT("ASPropExpectSelfTest"), /*bCreatePhysics=*/false));
	UWorld* TestWorld = HeadlessWorld.GetWorld();
	REQUIRE(TestWorld != nullptr);

	const FString Script = TEXT(
		"UCLASS()\n"
		"class AExpectSelfTestActor : AActor\n"
		"{\n"
		"    UPROPERTY()\n"
		"    int32 Score = 0;\n"
		"    UFUNCTION(BlueprintOverride)\n"
		"    void BeginPlay()\n"
		"    {\n"
		"        Score = 77;\n"
		"    }\n"
		"}\n");

	FAngelscriptEngineStartupRequest Request;
	Request.bHostModulesReady = true;
	Request.bEngineInitialized = true;
	Request.ScriptPackageName = AngelscriptTest::Runner::MakeUniquePackageName(TEXT("ExpectSelfTest"));
	Request.bEnableModuleCache = false;
	FAngelscriptInMemorySource MemSource;
	MemSource.VirtualPath = TEXT("ExpectSelfTest.as");
	FTCHARToUTF8 Utf8(*Script);
	MemSource.SourceBytes.Append(reinterpret_cast<const uint8*>(Utf8.Get()), Utf8.Length());
	Request.InMemorySources.Add(MoveTemp(MemSource));

	FAngelscriptEngine Runtime;
	Runtime.Start(Request);
	ON_SCOPE_EXIT
	{
		Runtime.Stop();
		CollectGarbage(RF_NoFlags, true);
	};
	REQUIRE(Runtime.IsReady());

	UPackage* Pkg = FindPackage(nullptr, *Request.ScriptPackageName);
	REQUIRE(Pkg != nullptr);
	UClass* ActorCls = FindObject<UClass>(Pkg, TEXT("ExpectSelfTestActor"));
	if (ActorCls == nullptr)
	{
		ActorCls = FindObject<UClass>(Pkg, TEXT("AExpectSelfTestActor"));
	}
	REQUIRE(ActorCls != nullptr);

	HeadlessWorld.BeginPlay();
	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Spawned = TestWorld->SpawnActor<AActor>(ActorCls, FVector::ZeroVector, FRotator::ZeroRotator, SpawnParams);
	REQUIRE(Spawned != nullptr);
	if (!Spawned->HasActorBegunPlay())
	{
		Spawned->DispatchBeginPlay();
	}

	FString Diag;
	CHECK(AngelscriptTest::Runner::VerifyObjectPropertyExpectation(Spawned, TEXT("Score"), TEXT("77"), Diag));
	CHECK_FALSE(AngelscriptTest::Runner::VerifyObjectPropertyExpectation(Spawned, TEXT("Score"), TEXT("99"), Diag));
	CHECK(Diag.Contains(TEXT("Score")));
}

TEST_CASE("Authored.Unreal.BeginPlay.Actors", "[Authored][Unreal][BeginPlay]")
{
	AngelscriptTest::FAngelscriptTestCaseQuery Query;
	Query.RequiredTopics = { TEXT("Unreal"), TEXT("BeginPlay"), TEXT("GameTest") };
	Query.ExcludedTopics = { TEXT("CompileFail"), TEXT("RuntimeFail"), TEXT("Deferred"), TEXT("ManualOnly") };

	AngelscriptTest::Runner::FHostConfig Host;
	Host.PackagePrefix = TEXT("UnrealActorBP");
	const AngelscriptTest::Runner::FSuiteRunReport Report = AngelscriptTest::Runner::RunActorBeginPlayBatch(Query, Host);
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
