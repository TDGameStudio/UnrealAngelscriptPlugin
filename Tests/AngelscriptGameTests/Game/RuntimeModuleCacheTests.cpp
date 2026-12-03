#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"

#include "Core/AngelscriptEngine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
	int32 ReadActorIntProp(UObject* Obj, const TCHAR* Name)
	{
		if (!Obj) return -1;
		const FIntProperty* Prop = FindFProperty<FIntProperty>(Obj->GetClass(), FName(Name));
		return Prop ? Prop->GetPropertyValue_InContainer(Obj) : -999;
	}
}

TEST_CASE("AngelscriptBind.Game.ModuleCache.CookedBaseActorHitAndRuntimeReload", "[Game][ModuleCache]")
{
	using namespace AngelscriptBindTests;

	const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString BaseDir = FPaths::ConvertRelativePathToFull(
		FPaths::ProjectSavedDir() / TEXT("AgentTemp/game-module-cache") / Id);
	const FString SourceRoot = BaseDir / TEXT("Scripts");
	const FString OverlayRoot = BaseDir / TEXT("Overlay");
	const FString CookedRoot = BaseDir / TEXT("Cooked");
	IFileManager::Get().MakeDirectory(*SourceRoot, true);
	IFileManager::Get().MakeDirectory(*OverlayRoot, true);
	IFileManager::Get().MakeDirectory(*CookedRoot, true);

	ON_SCOPE_EXIT
	{
		IFileManager::Get().DeleteDirectory(*BaseDir, false, true);
	};

	const FString ScriptV1 = TEXT(
		"class AGameCacheTestActor : AActor {\n"
		"    UPROPERTY() int Score = 0;\n"
		"    UFUNCTION(BlueprintOverride) void BeginPlay() { Score = 100; }\n"
		"    UFUNCTION() int ComputeScore() { return Score + 23; }\n"
		"}\n"
	);
	ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(ScriptV1, *(SourceRoot / TEXT("GameCacheActor.as")))));

	int32 RunCounter = 0;
	auto MakeReq = [&](const FString& Overlay, const FString& Cooked, bool bAllowWrites)
	{
		++RunCounter;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = FString::Printf(TEXT("/Script/ASGameModCache_%s_%d"), *Id, RunCounter);
		Req.bEnableModuleCache = true;
		Req.CacheOverlayRootOverride = Overlay;
		Req.CookedCacheBaseRootOverride = Cooked;
		Req.bAllowCacheWrites = bAllowWrites;
		Req.bSynchronousCacheWrite = true;
		return Req;
	};

	// 1. Cold compile and export cooked cache
	{
		const FString BuildOverlay = BaseDir / TEXT("BuildOverlay");
		FAngelscriptEngine Engine1;
		Engine1.Start(MakeReq(BuildOverlay, CookedRoot, true));
		ASSERT_THAT(IsTrue(Engine1.IsReady(), *Engine1.GetDiagnostic()));
		FString ExportErr;
		ASSERT_THAT(IsTrue(Engine1.ExportCookedModuleCache(CookedRoot, ExportErr), *ExportErr));
		Engine1.Stop();
	}

	// 2. Packaged Runtime starts from read-only CookedBase, spawns AActor in HeadlessGameWorld, then hot-reloads modified .as
	{
		FAngelscriptEngine Runtime;
		Runtime.Start(MakeReq(OverlayRoot, CookedRoot, true));
		ASSERT_THAT(IsTrue(Runtime.IsReady(), *Runtime.GetDiagnostic()));
		ASSERT_THAT(AreEqual(1, Runtime.GetLastModuleCacheStats().HitFromCookedBase));
		ASSERT_THAT(AreEqual(0, Runtime.GetLastModuleCacheStats().CompiledModules));

		FHeadlessGameWorld World;
		ASSERT_THAT(IsTrue(World.Create(TEXT("ASGameCache1")), *World.LastError));
		UClass* ActorClass = Runtime.FindScriptClass(TEXT("AGameCacheTestActor"));
		ASSERT_THAT(IsNotNull(ActorClass));
		AActor* Actor = World.SpawnActor(ActorClass);
		ASSERT_THAT(IsNotNull(Actor));
		World.BeginPlay();
		ASSERT_THAT(AreEqual(100, ReadActorIntProp(Actor, TEXT("Score"))));

		UFunction* ComputeFn = ActorClass->FindFunctionByName(TEXT("ComputeScore"));
		ASSERT_THAT(IsNotNull(ComputeFn));
		struct FScoreParams { int32 ReturnValue = 0; } Params;
		Actor->ProcessEvent(ComputeFn, &Params);
		ASSERT_THAT(AreEqual(123, Params.ReturnValue));

		// Modify loose .as during Runtime and reload
		const FString ScriptV2 = TEXT(
			"class AGameCacheTestActor : AActor {\n"
			"    UPROPERTY() int Score = 0;\n"
			"    UFUNCTION(BlueprintOverride) void BeginPlay() { Score = 500; }\n"
			"    UFUNCTION() int ComputeScore() { return Score + 777; }\n"
			"}\n"
		);
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(ScriptV2, *(SourceRoot / TEXT("GameCacheActor.as")))));
		const EAngelscriptSourceReloadResult ReloadRes = Runtime.ReloadSources(EAngelscriptSourceReloadMode::Compatible);
		ASSERT_THAT(AreEqual(int32(EAngelscriptSourceReloadResult::Applied), int32(ReloadRes)));

		Params.ReturnValue = 0;
		Actor->ProcessEvent(ComputeFn, &Params);
		ASSERT_THAT(AreEqual(877, Params.ReturnValue));
		Runtime.Stop();
	}

	// 3. Next Packaged Runtime restart hits updated Overlay directly (0 compiles!)
	{
		FAngelscriptEngine Runtime2;
		Runtime2.Start(MakeReq(OverlayRoot, CookedRoot, true));
		ASSERT_THAT(IsTrue(Runtime2.IsReady(), *Runtime2.GetDiagnostic()));
		ASSERT_THAT(AreEqual(1, Runtime2.GetLastModuleCacheStats().HitFromOverlay));
		ASSERT_THAT(AreEqual(0, Runtime2.GetLastModuleCacheStats().CompiledModules));

		FHeadlessGameWorld World;
		ASSERT_THAT(IsTrue(World.Create(TEXT("ASGameCache2")), *World.LastError));
		UClass* ActorClass = Runtime2.FindScriptClass(TEXT("AGameCacheTestActor"));
		ASSERT_THAT(IsNotNull(ActorClass));
		AActor* Actor = World.SpawnActor(ActorClass);
		ASSERT_THAT(IsNotNull(Actor));
		World.BeginPlay();
		ASSERT_THAT(AreEqual(500, ReadActorIntProp(Actor, TEXT("Score"))));
		Runtime2.Stop();
	}
}

TEST_CASE("AngelscriptBind.Game.ModuleCache.ExportToolFixturePack", "[Game][ModuleCache][AngelscriptTool]")
{
	using namespace AngelscriptBindTests;

	const FString EnvOutDir = FPlatformMisc::GetEnvironmentVariable(TEXT("AS_TOOL_EXPORT_FIXTURE_ROOT"));
	const bool bKeepOutput = !EnvOutDir.IsEmpty();
	const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString BaseDir = bKeepOutput
		? FPaths::ConvertRelativePathToFull(EnvOutDir)
		: FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/tool-fixture-export") / Id);
	const FString SourceRoot = BaseDir / TEXT("Script");
	const FString CacheRoot = BaseDir / TEXT("Saved/AngelscriptCache");

	IFileManager::Get().MakeDirectory(*SourceRoot, true);
	IFileManager::Get().MakeDirectory(*CacheRoot, true);

	ON_SCOPE_EXIT
	{
		if (!bKeepOutput)
		{
			IFileManager::Get().DeleteDirectory(*BaseDir, false, true);
		}
	};

	const FString SharedLibCode = TEXT(
		"namespace SharedLib {\n"
		"    int AddNumbers(int A, int B) { return A + B; }\n"
		"}\n"
		"class ASharedBaseActor : AActor {\n"
		"    UPROPERTY() int BaseScore = 42;\n"
		"    UFUNCTION() int GetBaseScore() const { return BaseScore; }\n"
		"}\n"
	);
	ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(SharedLibCode, *(SourceRoot / TEXT("SharedLib.as")))));

	FAngelscriptEngineStartupRequest Req;
	Req.bHostModulesReady = true;
	Req.bEngineInitialized = true;
	Req.SourceRoots.Add(SourceRoot);
	Req.ScriptPackageName = FString::Printf(TEXT("/Script/ASToolFixture_%s"), *Id);
	Req.bEnableModuleCache = true;
	Req.CacheOverlayRootOverride = CacheRoot;
	Req.bAllowCacheWrites = true;
	Req.bSynchronousCacheWrite = true;

	FAngelscriptEngine Engine;
	Engine.Start(Req);
	ASSERT_THAT(IsTrue(Engine.IsReady(), *Engine.GetDiagnostic()));
	ASSERT_THAT(AreEqual(1, Engine.GetLastModuleCacheStats().CompiledModules));
	Engine.Stop();

	TArray<FString> FoundPacks;
	IFileManager::Get().FindFilesRecursive(FoundPacks, *CacheRoot, TEXT("ModuleCache.aspack"), true, false);
	ASSERT_THAT(IsTrue(FoundPacks.Num() >= 1));
	ASSERT_THAT(IsTrue(IFileManager::Get().FileSize(*FoundPacks[0]) > 4096));
}
#endif
