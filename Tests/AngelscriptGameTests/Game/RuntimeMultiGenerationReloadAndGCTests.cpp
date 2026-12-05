#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"

#include "Core/AngelscriptEngine.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "UObject/GarbageCollection.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace RuntimeMultiGenerationReloadAndGCTests_Private
{
	static int32 ReadIntProp(UObject* Obj, const TCHAR* Name)
	{
		if (Obj == nullptr)
		{
			return -999999;
		}
		const FIntProperty* Prop = FindFProperty<FIntProperty>(Obj->GetClass(), FName(Name));
		return Prop != nullptr ? Prop->GetPropertyValue_InContainer(Obj) : -999998;
	}

	static bool WriteIntProp(UObject* Obj, const TCHAR* Name, int32 Value)
	{
		if (Obj == nullptr)
		{
			return false;
		}
		const FIntProperty* Prop = FindFProperty<FIntProperty>(Obj->GetClass(), FName(Name));
		if (Prop == nullptr)
		{
			return false;
		}
		Prop->SetPropertyValue_InContainer(Obj, Value);
		return true;
	}

	static int32 CallIntMethod(UObject* Obj, const TCHAR* FuncName)
	{
		if (Obj == nullptr)
		{
			return -999999;
		}
		UFunction* Fn = Obj->GetClass()->FindFunctionByName(FName(FuncName));
		if (Fn == nullptr)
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

namespace AngelscriptGameTests_Game_RuntimeMultiGenerationReloadAndGCTests
{
	using namespace AngelscriptBindTests;
	using namespace RuntimeMultiGenerationReloadAndGCTests_Private;

	TEST_CASE("AngelscriptBind.Game.HotReload.MultiGenerationReloadRollbackRecoveryAndGC", "[Game][HotReload]")
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/game-multigen") / Id);
		IFileManager::Get().MakeDirectory(*SourceRoot, true);
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		const FString ScriptPath = SourceRoot / TEXT("MultiGenActor.as");

		// v1: baseline
		const FString ScriptV1 = TEXT(
			"class AMultiGenActor : AActor\n"
			"{\n"
			"    UPROPERTY() int Health = 50;\n"
			"    UPROPERTY() int Bonus = 10;\n"
			"    UFUNCTION(BlueprintOverride) void BeginPlay() { Health = 120; }\n"
			"    int ComputeExtra() const { return 0; }\n"
			"    UFUNCTION() int GetScore() { return Health + Bonus + ComputeExtra(); }\n"
			"}\n");
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(ScriptV1, *ScriptPath)));

		FAngelscriptEngine Engine;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = FString::Printf(TEXT("/Script/ASGameMultiGen_%s"), *Id);
		Req.bEnableModuleCache = false;
		Engine.Start(Req);
		ON_SCOPE_EXIT
		{
			Engine.Stop();
		};
		ASSERT_THAT(IsTrue(Engine.IsReady(), *Engine.GetDiagnostic()));

		FHeadlessGameWorld World;
		ASSERT_THAT(IsTrue(World.Create(TEXT("ASMultiGenWorld")), *World.LastError));

		UClass* ActorClass = Engine.FindScriptClass(TEXT("AMultiGenActor"));
		ASSERT_THAT(IsNotNull(ActorClass));

		AActor* ActorA = World.SpawnActor(ActorClass);
		AActor* ActorB = World.SpawnActor(ActorClass);
		ASSERT_THAT(IsNotNull(ActorA));
		ASSERT_THAT(IsNotNull(ActorB));

		World.BeginPlay();
		ASSERT_THAT(IsTrue(WriteIntProp(ActorB, TEXT("Health"), 300)));

		ASSERT_THAT(AreEqual(120, ReadIntProp(ActorA, TEXT("Health"))));
		ASSERT_THAT(AreEqual(130, CallIntMethod(ActorA, TEXT("GetScore"))));
		ASSERT_THAT(AreEqual(300, ReadIntProp(ActorB, TEXT("Health"))));
		ASSERT_THAT(AreEqual(310, CallIntMethod(ActorB, TEXT("GetScore"))));

		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsTrue(IsValid(ActorA)));
		ASSERT_THAT(IsTrue(IsValid(ActorB)));
		ASSERT_THAT(AreEqual(130, CallIntMethod(ActorA, TEXT("GetScore"))));

		// v2: first soft reload (body + BeginPlay edit)
		const FString ScriptV2 = TEXT(
			"class AMultiGenActor : AActor\n"
			"{\n"
			"    UPROPERTY() int Health = 50;\n"
			"    UPROPERTY() int Bonus = 10;\n"
			"    UFUNCTION(BlueprintOverride) void BeginPlay() { Health = 200; }\n"
			"    int ComputeExtra() const { return 0; }\n"
			"    UFUNCTION() int GetScore() { return Health * 2 + Bonus + ComputeExtra(); }\n"
			"}\n");
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(ScriptV2, *ScriptPath)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		ASSERT_THAT(AreEqual(120, ReadIntProp(ActorA, TEXT("Health"))));
		ASSERT_THAT(AreEqual(250, CallIntMethod(ActorA, TEXT("GetScore"))));
		ASSERT_THAT(AreEqual(300, ReadIntProp(ActorB, TEXT("Health"))));
		ASSERT_THAT(AreEqual(610, CallIntMethod(ActorB, TEXT("GetScore"))));

		// Spawn ActorC under v2
		AActor* ActorC = World.SpawnActor(ActorClass);
		ASSERT_THAT(IsNotNull(ActorC));
		ActorC->DispatchBeginPlay();
		ASSERT_THAT(AreEqual(200, ReadIntProp(ActorC, TEXT("Health"))));
		ASSERT_THAT(AreEqual(410, CallIntMethod(ActorC, TEXT("GetScore"))));

		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsTrue(IsValid(ActorA) && IsValid(ActorB) && IsValid(ActorC)));
		ASSERT_THAT(AreEqual(250, CallIntMethod(ActorA, TEXT("GetScore"))));
		ASSERT_THAT(AreEqual(610, CallIntMethod(ActorB, TEXT("GetScore"))));
		ASSERT_THAT(AreEqual(410, CallIntMethod(ActorC, TEXT("GetScore"))));

		// v3: second soft reload (helper + score logic edit)
		const FString ScriptV3 = TEXT(
			"class AMultiGenActor : AActor\n"
			"{\n"
			"    UPROPERTY() int Health = 50;\n"
			"    UPROPERTY() int Bonus = 10;\n"
			"    UFUNCTION(BlueprintOverride) void BeginPlay() { Health = 200; }\n"
			"    int ComputeExtra() const { return 7; }\n"
			"    UFUNCTION() int GetScore() { return Health * 3 + Bonus + ComputeExtra(); }\n"
			"}\n");
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(ScriptV3, *ScriptPath)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		ASSERT_THAT(AreEqual(377, CallIntMethod(ActorA, TEXT("GetScore"))));
		ASSERT_THAT(AreEqual(917, CallIntMethod(ActorB, TEXT("GetScore"))));
		ASSERT_THAT(AreEqual(617, CallIntMethod(ActorC, TEXT("GetScore"))));

		// Guarded structural edit attempt in headless world leaves v3 live actors intact
		const FString ScriptStructural = TEXT(
			"class AMultiGenActor : AActor\n"
			"{\n"
			"    UPROPERTY() int Armor = 25;\n"
			"    UPROPERTY() int Health = 50;\n"
			"    UPROPERTY() int Bonus = 10;\n"
			"    UFUNCTION(BlueprintOverride) void BeginPlay() { Health = 200; }\n"
			"    int ComputeExtra() const { return 7; }\n"
			"    UFUNCTION() int GetScore() { return Health * 3 + Bonus + Armor; }\n"
			"}\n");
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(ScriptStructural, *ScriptPath)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::RequiresStructuralReload),
			int32(Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(AreEqual(377, CallIntMethod(ActorA, TEXT("GetScore"))));
		ASSERT_THAT(AreEqual(917, CallIntMethod(ActorB, TEXT("GetScore"))));
		ASSERT_THAT(AreEqual(617, CallIntMethod(ActorC, TEXT("GetScore"))));

		// Invalid syntax compile-fail rollback: v3 must keep executing cleanly
		const FString ScriptInvalid = TEXT(
			"class AMultiGenActor : AActor\n"
			"{\n"
			"    UPROPERTY() int Health = ;\n"
			"    UFUNCTION() int GetScore() { return ???; }\n"
			"}\n");
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(ScriptInvalid, *ScriptPath)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Failed),
			int32(Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));
		ASSERT_THAT(IsFalse(Engine.GetDiagnostic().IsEmpty()));

		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsTrue(IsValid(ActorA) && IsValid(ActorB) && IsValid(ActorC)));
		ASSERT_THAT(AreEqual(120, ReadIntProp(ActorA, TEXT("Health"))));
		ASSERT_THAT(AreEqual(300, ReadIntProp(ActorB, TEXT("Health"))));
		ASSERT_THAT(AreEqual(200, ReadIntProp(ActorC, TEXT("Health"))));
		ASSERT_THAT(AreEqual(377, CallIntMethod(ActorA, TEXT("GetScore"))));
		ASSERT_THAT(AreEqual(917, CallIntMethod(ActorB, TEXT("GetScore"))));
		ASSERT_THAT(AreEqual(617, CallIntMethod(ActorC, TEXT("GetScore"))));

		// v4: recovery to new valid version after compile failure
		const FString ScriptV4 = TEXT(
			"class AMultiGenActor : AActor\n"
			"{\n"
			"    UPROPERTY() int Health = 50;\n"
			"    UPROPERTY() int Bonus = 10;\n"
			"    UFUNCTION(BlueprintOverride) void BeginPlay() { Health = 250; }\n"
			"    int ComputeExtra() const { return 1000; }\n"
			"    UFUNCTION() int GetScore() { return Health + Bonus + ComputeExtra(); }\n"
			"}\n");
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(ScriptV4, *ScriptPath)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		ASSERT_THAT(AreEqual(120, ReadIntProp(ActorA, TEXT("Health"))));
		ASSERT_THAT(AreEqual(300, ReadIntProp(ActorB, TEXT("Health"))));
		ASSERT_THAT(AreEqual(200, ReadIntProp(ActorC, TEXT("Health"))));
		ASSERT_THAT(AreEqual(1130, CallIntMethod(ActorA, TEXT("GetScore"))));
		ASSERT_THAT(AreEqual(1310, CallIntMethod(ActorB, TEXT("GetScore"))));
		ASSERT_THAT(AreEqual(1210, CallIntMethod(ActorC, TEXT("GetScore"))));

		// Final GC verification
		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsTrue(IsValid(ActorA) && IsValid(ActorB) && IsValid(ActorC)));
		ASSERT_THAT(AreEqual(1130, CallIntMethod(ActorA, TEXT("GetScore"))));
		ASSERT_THAT(AreEqual(1310, CallIntMethod(ActorB, TEXT("GetScore"))));
		ASSERT_THAT(AreEqual(1210, CallIntMethod(ActorC, TEXT("GetScore"))));
	}

	TEST_CASE("AngelscriptBind.Game.HotReload.MultiModuleActorDependencyReloadAndGC", "[Game][HotReload]")
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/hotreload-tests/game-multimod") / Id);
		IFileManager::Get().MakeDirectory(*SourceRoot, true);
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
			CollectGarbage(RF_NoFlags, true);
		};

		const FString HelperPath = SourceRoot / TEXT("DamageFormula.as");
		const FString ActorPath = SourceRoot / TEXT("CombatActor.as");

		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(
			TEXT("int CalcDamage(int Base) { return Base + 5; }\n"),
			*HelperPath)));
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(
			TEXT(
				"import DamageFormula;\n"
				"class ACombatReloadActor : AActor\n"
				"{\n"
				"    UPROPERTY() int BasePower = 20;\n"
				"    UFUNCTION() int DealDamage() { return CalcDamage(BasePower); }\n"
				"}\n"),
			*ActorPath)));

		FAngelscriptEngine Engine;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = FString::Printf(TEXT("/Script/ASGameMultiMod_%s"), *Id);
		Req.bEnableModuleCache = false;
		Engine.Start(Req);
		ON_SCOPE_EXIT
		{
			Engine.Stop();
		};
		ASSERT_THAT(IsTrue(Engine.IsReady(), *Engine.GetDiagnostic()));

		FHeadlessGameWorld World;
		ASSERT_THAT(IsTrue(World.Create(TEXT("ASMultiModWorld")), *World.LastError));

		UClass* ActorClass = Engine.FindScriptClass(TEXT("ACombatReloadActor"));
		ASSERT_THAT(IsNotNull(ActorClass));
		AActor* Actor = World.SpawnActor(ActorClass);
		ASSERT_THAT(IsNotNull(Actor));
		World.BeginPlay();

		ASSERT_THAT(IsTrue(WriteIntProp(Actor, TEXT("BasePower"), 40)));
		ASSERT_THAT(AreEqual(45, CallIntMethod(Actor, TEXT("DealDamage"))));

		// Update helper module only; dependent actor immediately executes updated formula
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(
			TEXT("int CalcDamage(int Base) { return Base * 2 + 1; }\n"),
			*HelperPath)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(IsTrue(IsValid(Actor)));
		ASSERT_THAT(AreEqual(40, ReadIntProp(Actor, TEXT("BasePower"))));
		ASSERT_THAT(AreEqual(81, CallIntMethod(Actor, TEXT("DealDamage"))));

		// Break helper module -> rollback retains v2 (81)
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(
			TEXT("int CalcDamage(int Base) { return @@@; }\n"),
			*HelperPath)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Failed),
			int32(Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(AreEqual(81, CallIntMethod(Actor, TEXT("DealDamage"))));

		// Recover helper module -> v3 (Base * 3)
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(
			TEXT("int CalcDamage(int Base) { return Base * 3; }\n"),
			*HelperPath)));
		ASSERT_THAT(AreEqual(
			int32(EAngelscriptSourceReloadResult::Applied),
			int32(Engine.ReloadSources(EAngelscriptSourceReloadMode::Compatible))));

		CollectGarbage(RF_NoFlags, true);
		ASSERT_THAT(AreEqual(40, ReadIntProp(Actor, TEXT("BasePower"))));
		ASSERT_THAT(AreEqual(120, CallIntMethod(Actor, TEXT("DealDamage"))));
	}
}
#endif // WITH_ANGELSCRIPT_TESTS
