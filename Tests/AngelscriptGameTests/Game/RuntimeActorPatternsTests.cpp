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
namespace RuntimeActorPatternsTests_Private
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

namespace AngelscriptGameTests_Game_RuntimeActorPatternsTests
{
	using namespace AngelscriptBindTests;
	using namespace RuntimeActorPatternsTests_Private;

	TEST_CASE("AngelscriptBind.Game.ActorPatterns.MixinAndDefaultComponentInheritance", "[Game][ActorPatterns]")
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/game-actor-patterns") / Id);
		IFileManager::Get().MakeDirectory(*SourceRoot, true);
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
		};

		const FString Script = TEXT(
			"void ScaleActorUniform(AActor Actor, float64 Factor) {\n"
			"    Actor.SetActorScale3D(FVector(Factor, Factor, Factor));\n"
			"}\n"
			"class ABasePatternActor : AActor {\n"
			"    UPROPERTY(DefaultComponent, RootComponent)\n"
			"    USceneComponent RootScene;\n"
			"    UPROPERTY() int BaseReady = 0;\n"
			"    UFUNCTION(BlueprintOverride) void BeginPlay() {\n"
			"        BaseReady = 10;\n"
			"    }\n"
			"}\n"
			"class ADerivedPatternActor : ABasePatternActor {\n"
			"    UPROPERTY(DefaultComponent, Attach = RootScene)\n"
			"    USceneComponent ChildScene;\n"
			"    UPROPERTY() int DerivedReady = 0;\n"
			"    UFUNCTION(BlueprintOverride) void BeginPlay() {\n"
			"        Super::BeginPlay();\n"
			"        DerivedReady = BaseReady + 25;\n"
			"        ScaleActorUniform(this, 3.0);\n"
			"    }\n"
			"    UFUNCTION() int VerifyAll() {\n"
			"        if (RootScene == nullptr || ChildScene == nullptr) return -1;\n"
			"        if (ChildScene.GetAttachParent() != RootScene) return -2;\n"
			"        return DerivedReady + 150;\n"
			"    }\n"
			"}\n");
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Script, *(SourceRoot / TEXT("ActorPatterns.as")))));

		FAngelscriptEngine Engine;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = FString::Printf(TEXT("/Script/ASGameActorPat_%s"), *Id);
		Req.bEnableModuleCache = false;
		Engine.Start(Req);
		ASSERT_THAT(IsTrue(Engine.IsReady(), *Engine.GetDiagnostic()));

		FHeadlessGameWorld World;
		ASSERT_THAT(IsTrue(World.Create(TEXT("ASActorPatternsWorld")), *World.LastError));

		UClass* DerivedClass = Engine.FindScriptClass(TEXT("ADerivedPatternActor"));
		ASSERT_THAT(IsNotNull(DerivedClass));
		AActor* Actor = World.SpawnActor(DerivedClass);
		ASSERT_THAT(IsNotNull(Actor));
		World.BeginPlay();

		ASSERT_THAT(AreEqual(10, ReadIntProp(Actor, TEXT("BaseReady"))));
		ASSERT_THAT(AreEqual(35, ReadIntProp(Actor, TEXT("DerivedReady"))));
		// Verify the script helper mutated the real UE AActor scale
		const FVector Scale = Actor->GetActorScale3D();
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Scale.X, 3.0, 0.01)));
		ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Scale.Z, 3.0, 0.01)));
		ASSERT_THAT(AreEqual(185, CallIntMethod(Actor, TEXT("VerifyAll"))));

		Engine.Stop();
	}

	TEST_CASE("AngelscriptBind.Game.ActorPatterns.SpawnActorAndCrossActorEventCommunication", "[Game][ActorPatterns]")
	{
		const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
		const FString SourceRoot = FPaths::ConvertRelativePathToFull(
			FPaths::ProjectSavedDir() / TEXT("AgentTemp/game-actor-spawn-events") / Id);
		IFileManager::Get().MakeDirectory(*SourceRoot, true);
		ON_SCOPE_EXIT
		{
			IFileManager::Get().DeleteDirectory(*SourceRoot, false, true);
		};

		const FString Script = TEXT(
			"class AReceiverActor : AActor {\n"
			"    UPROPERTY() int ReceivedTotal = 0;\n"
			"    UFUNCTION() void OnPing(int Delta) {\n"
			"        ReceivedTotal += Delta;\n"
			"    }\n"
			"}\n"
			"class ASpawnerCoordinatorActor : AActor {\n"
			"    UPROPERTY() int ObservedResult = 0;\n"
			"    UPROPERTY() int FoundCountBeforeDestroy = 0;\n"
			"    UFUNCTION() int RunSpawnAndBroadcast() {\n"
			"        AReceiverActor Target = Cast<AReceiverActor>(SpawnActor(AReceiverActor::StaticClass()));\n"
			"        if (Target == nullptr) return -1;\n"
			"        TArray<AReceiverActor> Found;\n"
			"        GetAllActorsOfClass(Found);\n"
			"        FoundCountBeforeDestroy = Found.Num();\n"
			"        Target.OnPing(15);\n"
			"        Target.OnPing(27);\n"
			"        ObservedResult = Target.ReceivedTotal;\n"
			"        Target.DestroyActor();\n"
			"        return ObservedResult + FoundCountBeforeDestroy * 100;\n"
			"    }\n"
			"}\n");
		ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Script, *(SourceRoot / TEXT("SpawnEvents.as")))));

		FAngelscriptEngine Engine;
		FAngelscriptEngineStartupRequest Req;
		Req.bHostModulesReady = true;
		Req.bEngineInitialized = true;
		Req.SourceRoots.Add(SourceRoot);
		Req.ScriptPackageName = FString::Printf(TEXT("/Script/ASGameSpawnEvt_%s"), *Id);
		Req.bEnableModuleCache = false;
		Engine.Start(Req);
		ASSERT_THAT(IsTrue(Engine.IsReady(), *Engine.GetDiagnostic()));

		FHeadlessGameWorld World;
		ASSERT_THAT(IsTrue(World.Create(TEXT("ASSpawnEventsWorld")), *World.LastError));

		UClass* CoordClass = Engine.FindScriptClass(TEXT("ASpawnerCoordinatorActor"));
		ASSERT_THAT(IsNotNull(CoordClass));
		AActor* Coord = World.SpawnActor(CoordClass);
		ASSERT_THAT(IsNotNull(Coord));
		World.BeginPlay();

		// 15 + 27 + 1*100 = 142
		ASSERT_THAT(AreEqual(142, CallIntMethod(Coord, TEXT("RunSpawnAndBroadcast"))));
		ASSERT_THAT(AreEqual(42, ReadIntProp(Coord, TEXT("ObservedResult"))));
		ASSERT_THAT(AreEqual(1, ReadIntProp(Coord, TEXT("FoundCountBeforeDestroy"))));

		Engine.Stop();
	}
}
#endif // WITH_ANGELSCRIPT_TESTS
