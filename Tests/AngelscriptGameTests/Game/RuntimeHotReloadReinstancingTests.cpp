#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"

#include "Core/AngelscriptEngine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace RuntimeHotReloadReinstancingTests_Private
{
	static int32 ReadIntProp(UObject* Obj, const TCHAR* Name)
	{
		if (!Obj)
		{
			return -999999;
		}
		const FIntProperty* Prop = FindFProperty<FIntProperty>(Obj->GetClass(), FName(Name));
		return Prop ? Prop->GetPropertyValue_InContainer(Obj) : -999998;
	}

	static int32 CallIntMethod(UObject* Obj, const TCHAR* FuncName)
	{
		if (!Obj)
		{
			return -999999;
		}
		UFunction* Fn = Obj->GetClass()->FindFunctionByName(FName(FuncName));
		if (!Fn)
		{
			return -999998;
		}
		struct FParams
		{
			int32 ReturnValue = -999997;
		} Params;
		Obj->ProcessEvent(Fn, &Params);
		return Params.ReturnValue;
	}
}

namespace AngelscriptGameTests_Game_RuntimeHotReloadReinstancingTests
{
	using namespace AngelscriptBindTests;
	using namespace RuntimeHotReloadReinstancingTests_Private;

	TEST_CASE("AngelscriptBind.Game.HotReload.CompatibleReloadNoChangesAndStructuralGuard", "[Game][HotReload]")
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/game-hotreload-full") / Id);
		IFileManager::Get().MakeDirectory(*SourceRoot, true);
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
		};

		const FString ScriptPath = SourceRoot / TEXT("ReloadActor.as");
		const FString ScriptV1 = TEXT(
			"class AFullReloadActor : AActor {\n"
			"    UPROPERTY() int Health = 50;\n"
			"    UFUNCTION(BlueprintOverride) void BeginPlay() { Health = 120; }\n"
			"    UFUNCTION() int GetTotal() { return Health; }\n"
			"}\n");
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(ScriptV1, *ScriptPath)));

		FAngelscriptEngine Engine;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = FString::Printf(TEXT("/Script/ASGameFullReload_%s"), *Id);
		Req.bEnableModuleCache = false;
		Engine.Start(Req);
		ASSERT_THAT(IsTrue(Engine.IsReady(), *Engine.GetDiagnostic()));

		FHeadlessGameWorld World;
		ASSERT_THAT(IsTrue(World.Create(TEXT("ASFullReloadWorld")), *World.LastError));

		UClass* ClassV1 = Engine.FindScriptClass(TEXT("AFullReloadActor"));
		ASSERT_THAT(IsNotNull(ClassV1));
		AActor* ActorV1 = World.SpawnActor(ClassV1);
		ASSERT_THAT(IsNotNull(ActorV1));
		World.BeginPlay();
		ASSERT_THAT(AreEqual(120, ReadIntProp(ActorV1, TEXT("Health"))));
		ASSERT_THAT(AreEqual(120, CallIntMethod(ActorV1, TEXT("GetTotal"))));

		// 1. Unchanged files -> NoChanges
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::NoChanges),
			int32(Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		// 2. Compatible body-only edit -> Applied, preserves live ActorV1.Health == 120, updates GetTotal()
		const FString ScriptV2 = TEXT(
			"class AFullReloadActor : AActor {\n"
			"    UPROPERTY() int Health = 50;\n"
			"    UFUNCTION(BlueprintOverride) void BeginPlay() { Health = 200; }\n"
			"    UFUNCTION() int GetTotal() { return Health + 30; }\n"
			"}\n");
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(ScriptV2, *ScriptPath)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(AreEqual(120, ReadIntProp(ActorV1, TEXT("Health"))));
		ASSERT_THAT(AreEqual(150, CallIntMethod(ActorV1, TEXT("GetTotal"))));

		// Newly spawned actor gets updated BeginPlay()
		AActor* ActorV2 = World.SpawnActor(ClassV1);
		ASSERT_THAT(IsNotNull(ActorV2));
		ActorV2->DispatchBeginPlay();
		ASSERT_THAT(AreEqual(200, ReadIntProp(ActorV2, TEXT("Health"))));
		ASSERT_THAT(AreEqual(230, CallIntMethod(ActorV2, TEXT("GetTotal"))));

		// 3. Structural edit (adding a new UPROPERTY) in headless runtime -> RequiresStructuralReload, live actors stay intact
		const FString ScriptV3 = TEXT(
			"class AFullReloadActor : AActor {\n"
			"    UPROPERTY() int Shield = 35;\n"
			"    UPROPERTY() int Health = 50;\n"
			"    UFUNCTION(BlueprintOverride) void BeginPlay() { Health = 200; Shield = 80; }\n"
			"    UFUNCTION() int GetTotal() { return Health + Shield; }\n"
			"}\n");
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(ScriptV3, *ScriptPath)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::RequiresStructuralReload),
			int32(Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::RequiresStructuralReload),
			int32(Engine.ReloadSources(EAngelscriptSourceReloadMode::Structural))));

		// Live actors remain uncorrupted after rejected structural reload
		ASSERT_THAT(AreEqual(150, CallIntMethod(ActorV1, TEXT("GetTotal"))));
		ASSERT_THAT(AreEqual(230, CallIntMethod(ActorV2, TEXT("GetTotal"))));

		Engine.Stop();
	}
}
#endif // WITH_ANGELSCRIPT_TESTS
