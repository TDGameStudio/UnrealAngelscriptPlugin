#include "TestHarness.h"

#include "Components/SceneComponent.h"
#include "Core/AngelscriptEngine.h"
#include "Core/AngelscriptCodeMode.h"
#include "Engine/World.h"
#include "Framework/Catalog/AngelscriptTestCode.h"
#include "Game/HeadlessGameWorld.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "HAL/IConsoleManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"

namespace CodeModeMultiWorldAndGCTests_Private
{
	struct FScopedTempScriptRoot
	{
		FString Root;

		FScopedTempScriptRoot()
			: Root(FPaths::ProjectSavedDir() / TEXT("AgentTemp") / (TEXT("CodeModeGame_") + FGuid::NewGuid().ToString(EGuidFormats::Digits)))
		{
			IFileManager::Get().MakeDirectory(*Root, true);
			FFileHelper::SaveStringToFile(TEXT("void __CodeModeSeed() {}\n"), *(Root / TEXT("Seed.as")));
		}

		~FScopedTempScriptRoot()
		{
			IFileManager::Get().DeleteDirectory(*Root, false, true);
		}
	};

	static FString LoadCaseCode(const TCHAR* FileTag, const TCHAR* VersionTag)
	{
		INFO("LoadCaseCode: " << TCHAR_TO_UTF8(FileTag) << " :: " << TCHAR_TO_UTF8(VersionTag));
		AngelscriptTest::FAngelscriptTestCode& Catalog = AngelscriptTest::FAngelscriptTestCode::GetInstance();
		if (!Catalog.IsActivated())
		{
			Catalog.ActivateRegistrations();
		}
		const AngelscriptTest::FAngelscriptTestSourceResult Res = Catalog.Get(FileTag, VersionTag);
		REQUIRE(Res.IsSuccess());
		REQUIRE(Res.GetCase() != nullptr);
		const AngelscriptTest::FAngelscriptTestSource Src = Res.GetCase()->GetSource();
		const TConstArrayView<uint8> Bytes = Src.GetBytes();
		const FUTF8ToTCHAR Conv(reinterpret_cast<const ANSICHAR*>(Bytes.GetData()), Bytes.Num());
		return FString(Conv.Length(), Conv.Get());
	}

	static FString FormatDiagnostics(const FAngelscriptCodeModeResult& Res)
	{
		FString Out = Res.ErrorMessage;
		for (const FAngelscriptCodeModeDiagnostic& D : Res.Diagnostics)
		{
			Out += FString::Printf(TEXT("\n  [%d:%d] %s"), D.UserRow, D.Column, *D.Message);
		}
		return Out;
	}
}

TEST_CASE("AngelscriptGame.CodeMode.MultiWorldActorInspectionAndGCHygiene", "[Game][CodeMode]")
{
	using namespace CodeModeMultiWorldAndGCTests_Private;

	IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.CodeMode.Enabled"));
	REQUIRE(CVar != nullptr);
	const int32 PrevEnabled = CVar->GetInt();
	CVar->Set(1);
	ON_SCOPE_EXIT { CVar->Set(PrevEnabled); };

	FScopedTempScriptRoot TempRoot;
	FAngelscriptEngineStartupRequest StartupReq;
	StartupReq.bHostModulesReady = true;
	StartupReq.bEngineInitialized = true;
	StartupReq.SourceRoots.Add(TempRoot.Root);
	StartupReq.ScriptPackageName = TEXT("/Script/ASCodeModeGame_MultiWorld");
	StartupReq.bEnableModuleCache = false;

	FAngelscriptEngine Engine;
	Engine.Start(StartupReq);
	ON_SCOPE_EXIT { Engine.Stop(); };
	REQUIRE(Engine.IsReady());

	AngelscriptBindTests::FHeadlessGameWorld WorldA;
	AngelscriptBindTests::FHeadlessGameWorld WorldB;
	REQUIRE(WorldA.Create(TEXT("CodeModeWorldA")));
	REQUIRE(WorldB.Create(TEXT("CodeModeWorldB")));
	REQUIRE(WorldA.GetWorld() != nullptr);
	REQUIRE(WorldB.GetWorld() != nullptr);

	// Seed a tagged actor with a root component in WorldA
	AActor* TaggedActor = WorldA.GetWorld()->SpawnActor<AActor>();
	REQUIRE(TaggedActor != nullptr);
	USceneComponent* RootComp = NewObject<USceneComponent>(TaggedActor, TEXT("SeedRoot"));
	TaggedActor->SetRootComponent(RootComp);
	RootComp->RegisterComponent();
	TaggedActor->Tags.Add(FName(TEXT("CodeModeTarget")));
	TaggedActor->Tags.Add(FName(TEXT("CodeModeMutable")));
	TaggedActor->Tags.Add(FName(TEXT("CodeModeMaterial")));

	// 1. MultiWorldIsolationAndGCHygiene: all 3 cases
	{
		FAngelscriptCodeModeRequest ReqA = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/MultiWorldIsolationAndGCHygiene"), TEXT("multiworld-identity-and-actor-count")),
			EAngelscriptCodeModeSourceMode::Statements);
		ReqA.WorldContextObject = WorldA.GetWorld();
		const FAngelscriptCodeModeResult ResA = FAngelscriptCodeModeRunner::Execute(Engine, ReqA);
		INFO(TCHAR_TO_UTF8(*FormatDiagnostics(ResA)));
		REQUIRE(ResA.bSucceeded);
		CHECK(ResA.WorldName.StartsWith(TEXT("CodeModeWorldA")));
		CHECK(ResA.WorldType == TEXT("Game"));
		CHECK_FALSE(ResA.ResultPayload.IsEmpty());

		FAngelscriptCodeModeRequest ReqB = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/MultiWorldIsolationAndGCHygiene"), TEXT("multiworld-identity-and-actor-count")),
			EAngelscriptCodeModeSourceMode::Statements);
		ReqB.WorldContextObject = WorldB.GetWorld();
		const FAngelscriptCodeModeResult ResB = FAngelscriptCodeModeRunner::Execute(Engine, ReqB);
		INFO(TCHAR_TO_UTF8(*FormatDiagnostics(ResB)));
		REQUIRE(ResB.bSucceeded);
		CHECK(ResB.WorldName.StartsWith(TEXT("CodeModeWorldB")));

		FAngelscriptCodeModeRequest SpawnReq = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/MultiWorldIsolationAndGCHygiene"), TEXT("multiworld-spawn-scoped-actor")),
			EAngelscriptCodeModeSourceMode::Statements,
			EAngelscriptCodeModeAccess::Mutate);
		SpawnReq.WorldContextObject = WorldB.GetWorld();
		const FAngelscriptCodeModeResult SpawnRes = FAngelscriptCodeModeRunner::Execute(Engine, SpawnReq);
		INFO(TCHAR_TO_UTF8(*FormatDiagnostics(SpawnRes)));
		REQUIRE(SpawnRes.bSucceeded);
		CHECK(SpawnRes.ResultPayload.Contains(TEXT("\"matchesBoundWorld\":true")));

		const FString HygieneCode = LoadCaseCode(
			TEXT("CodeMode/MultiWorldIsolationAndGCHygiene"),
			TEXT("repeated-eval-gc-hygiene-pass"));
		for (int32 Iter = 0; Iter < 5; ++Iter)
		{
			FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(
				HygieneCode,
				EAngelscriptCodeModeSourceMode::Statements,
				EAngelscriptCodeModeAccess::Mutate);
			Req.WorldContextObject = WorldA.GetWorld();
			const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
			INFO(TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
			REQUIRE(Res.bSucceeded);
		}
		CollectGarbage(GARBAGE_COLLECTION_KEEPFLAGS);
	}

	// 2. WorldActorInspectionAndFilter: both cases
	const TCHAR* InspectCases[] = {
		TEXT("inspect-world-and-filter-actors"),
		TEXT("inspect-tagged-actors-summary"),
	};
	for (const TCHAR* CaseTag : InspectCases)
	{
		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/WorldActorInspectionAndFilter"), CaseTag),
			EAngelscriptCodeModeSourceMode::Statements);
		Req.WorldContextObject = WorldA.GetWorld();
		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
		INFO("Case: " << TCHAR_TO_UTF8(CaseTag) << " | " << TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
		REQUIRE(Res.bSucceeded);
		CHECK_FALSE(Res.ResultPayload.IsEmpty());
	}

	// 3. ActorSpawnTransformAndComponents: both cases
	const TCHAR* SpawnCases[] = {
		TEXT("spawn-mutate-and-destroy-actor"),
		TEXT("inspect-and-toggle-scene-components"),
	};
	for (const TCHAR* CaseTag : SpawnCases)
	{
		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/ActorSpawnTransformAndComponents"), CaseTag),
			EAngelscriptCodeModeSourceMode::Statements,
			EAngelscriptCodeModeAccess::Mutate);
		Req.WorldContextObject = WorldA.GetWorld();
		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
		INFO("Case: " << TCHAR_TO_UTF8(CaseTag) << " | " << TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
		REQUIRE(Res.bSucceeded);
		CHECK_FALSE(Res.ResultPayload.IsEmpty());
	}

	// 4. MaterialMIDAndDataTableMutation: both cases
	const TCHAR* AssetCases[] = {
		TEXT("dynamic-material-parameter-roundtrip"),
		TEXT("transient-datatable-and-object-metadata"),
	};
	for (const TCHAR* CaseTag : AssetCases)
	{
		FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(
			LoadCaseCode(TEXT("CodeMode/MaterialMIDAndDataTableMutation"), CaseTag),
			EAngelscriptCodeModeSourceMode::Statements,
			EAngelscriptCodeModeAccess::Mutate);
		Req.WorldContextObject = WorldA.GetWorld();
		const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
		INFO("Case: " << TCHAR_TO_UTF8(CaseTag) << " | " << TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
		REQUIRE(Res.bSucceeded);
		CHECK_FALSE(Res.ResultPayload.IsEmpty());
	}
}

TEST_CASE("AngelscriptGame.CodeMode.Runner", "[CodeModeRunner]")
{
	using namespace CodeModeMultiWorldAndGCTests_Private;

	const FString ScriptPath = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_CODEMODE_SCRIPT"));
	if (ScriptPath.IsEmpty())
	{
		return;
	}

	IConsoleVariable* CVar = IConsoleManager::Get().FindConsoleVariable(TEXT("as.CodeMode.Enabled"));
	REQUIRE(CVar != nullptr);
	const int32 PrevEnabled = CVar->GetInt();
	CVar->Set(1);
	ON_SCOPE_EXIT
	{
		CVar->Set(PrevEnabled);
		FAngelscriptCodeModeRunner::ClearAllSessions();
	};

	FString SourceText;
	REQUIRE(FFileHelper::LoadFileToString(SourceText, *ScriptPath));

	FScopedTempScriptRoot TempRoot;
	FAngelscriptEngineStartupRequest StartupReq;
	StartupReq.bHostModulesReady = true;
	StartupReq.bEngineInitialized = true;
	StartupReq.SourceRoots.Add(TempRoot.Root);
	StartupReq.ScriptPackageName = TEXT("/Script/ASCodeModeGame_Runner");
	StartupReq.bEnableModuleCache = false;

	FAngelscriptEngine Engine;
	Engine.Start(StartupReq);
	ON_SCOPE_EXIT { Engine.Stop(); };
	REQUIRE(Engine.IsReady());

	const FString LibRoot = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_CODEMODE_LIB_ROOT"));
	if (!LibRoot.IsEmpty())
	{
		FString LoadErr;
		const bool bLoaded = FAngelscriptCodeModeRunner::LoadLibraryRoot(Engine, LibRoot, nullptr, &LoadErr);
		INFO("LoadLibraryRoot error: " << TCHAR_TO_UTF8(*LoadErr));
		REQUIRE(bLoaded);
	}

	AngelscriptBindTests::FHeadlessGameWorld GameWorld;
	REQUIRE(GameWorld.Create(TEXT("CodeModeGameRunnerWorld")));
	REQUIRE(GameWorld.GetWorld() != nullptr);

	FAngelscriptCodeModeRequest Req = FAngelscriptCodeModeRequest::ForCodeMode(
		SourceText,
		EAngelscriptCodeModeSourceMode::FullSource,
		EAngelscriptCodeModeAccess::ReadOnly);
	Req.Label = FPaths::GetBaseFilename(ScriptPath);
	Req.WorldContextObject = GameWorld.GetWorld();
	Req.InputJson = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_CODEMODE_INPUT_JSON"));
	Req.ArtifactRootDir = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_CODEMODE_ARTIFACT_DIR"));
	Req.TimeoutMs = 0;
	Req.MaxSteps = 0;
	Req.MaxOutputChars = 4 * 1024 * 1024;
	Req.MaxLogLines = 5000;

	const FAngelscriptCodeModeResult Res = FAngelscriptCodeModeRunner::Execute(Engine, Req);
	const FString OutputJsonPath = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_CODEMODE_OUTPUT_JSON"));
	if (!OutputJsonPath.IsEmpty())
	{
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(OutputJsonPath), true);
		FFileHelper::SaveStringToFile(
			FAngelscriptCodeModeRunner::ResultToJson(Res),
			*OutputJsonPath,
			FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
	}

	INFO(TCHAR_TO_UTF8(*FormatDiagnostics(Res)));
	REQUIRE(Res.bSucceeded);
}
