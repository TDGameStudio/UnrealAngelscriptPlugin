// Migrated from Legacy/FunctionLibraries/AngelscriptWorldCollisionFunctionLibrary{Component,Trace}Tests.cpp (all 2 methods).
#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "Components/ActorTestSpawner.h"
#include "Components/BoxComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/OverlapResult.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "angelscript.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace RuntimeWorldCollisionFunctionLibraryTestsPrivate
{
static UBoxComponent* AddCollisionBox(AActor& Owner, FName Name, const FVector& Extent, const FVector& Location)
{
	UBoxComponent* Box = NewObject<UBoxComponent>(&Owner, Name);
	check(Box != nullptr);
	Owner.AddInstanceComponent(Box);
	Owner.SetRootComponent(Box);
	Box->RegisterComponent();
	Box->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);
	Box->SetGenerateOverlapEvents(true);
	Box->SetBoxExtent(Extent);
	Box->SetWorldLocation(Location);
	return Box;
}

static bool StartModule(FAutomationTestBase& Test, FAngelscriptEngine& Runtime, const TCHAR* ModuleName, const FString& Source)
{
	const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
	const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/funclib-worldcollision") / Id);
	if (!IFileManager::Get().MakeDirectory(*Root, true)
		|| !FFileHelper::SaveStringToFile(Source, *(Root / (FString(ModuleName) + TEXT(".as")))))
	{
		Test.AddError(TEXT("Failed to write WorldCollision FunctionLibrary test script."));
		return false;
	}
	FAngelscriptEngineStartupRequest Request{ true, true };
	Request.SourceRoots.Add(Root);
	Request.ScriptPackageName = TEXT("/Script/AngelscriptFuncLibWorldCol_") + Id;
	Runtime.Start(Request);
	if (!Runtime.IsReady())
	{
		Test.AddError(FString::Printf(TEXT("WorldCollision module '%s' failed: %s"), ModuleName, *Runtime.GetDiagnostic()));
		return false;
	}
	return true;
}

TEST_CLASS_WITH_FLAGS(WorldCollisionFunctionLibrary, "Angelscript.UnitTest.Bindings",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(ComponentQueryEntrypointSmoke)
	{
		FAngelscriptEngine Runtime;
		if (!StartModule(*TestRunner, Runtime, TEXT("ASWorldCollisionComponentSmoke"), TEXT(R"AS(
			int VerifyComponentQueryEntrypointSmoke(UPrimitiveComponent QueryComponent)
			{
				TArray<FHitResult> Hits;
				TArray<FOverlapResult> Overlaps;

				FComponentQueryParams Params = FComponentQueryParams::DefaultComponentQueryParams;
				Params.AddIgnoredComponent(QueryComponent);

				FCollisionObjectQueryParams ObjectQueryParams;
				ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic);

				UWorld World = QueryComponent.GetWorld();
				const bool bSweep = World.ComponentSweepMulti(
					Hits, QueryComponent,
					FVector(-200.0f, 0.0f, 0.0f), FVector(200.0f, 0.0f, 0.0f),
					FQuat::Identity, Params);

				const bool bOverlap = World.ComponentOverlapMulti(
					Overlaps, QueryComponent,
					FVector(0.0f, 150.0f, 0.0f), FQuat::Identity,
					Params, ObjectQueryParams);

				return bSweep && bOverlap && Hits.Num() > 0 && Overlaps.Num() > 0 ? 1 : 0;
			}

			int VerifyNullComponentQueryGuards(UWorld World)
			{
				TArray<FHitResult> Hits;
				TArray<FOverlapResult> Overlaps;
				FComponentQueryParams Params = FComponentQueryParams::DefaultComponentQueryParams;
				FCollisionObjectQueryParams ObjectQueryParams;
				ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic);

				const bool bSweep = World.ComponentSweepMulti(
					Hits, nullptr,
					FVector(-200.0f, 0.0f, 0.0f), FVector(200.0f, 0.0f, 0.0f),
					FQuat::Identity, Params);

				const bool bOverlap = World.ComponentOverlapMulti(
					Overlaps, nullptr,
					FVector(0.0f, 150.0f, 0.0f), FQuat::Identity,
					Params, ObjectQueryParams);

				return !bSweep && !bOverlap && Hits.Num() == 0 && Overlaps.Num() == 0 ? 1 : 0;
			}
		)AS")))
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor& BlockingActor = Spawner.SpawnActor<AActor>();
		AddCollisionBox(BlockingActor, TEXT("WorldCollisionComponentContractBlocker"), FVector(50.0f), FVector::ZeroVector);
		AActor& OverlapActor = Spawner.SpawnActor<AActor>();
		AddCollisionBox(OverlapActor, TEXT("WorldCollisionComponentContractOverlap"), FVector(40.0f), FVector(0.0f, 150.0f, 0.0f));
		AActor& QueryActor = Spawner.SpawnActor<AActor>();
		UBoxComponent* QueryBox = AddCollisionBox(QueryActor, TEXT("WorldCollisionComponentContractQuery"), FVector(30.0f), FVector(300.0f, 0.0f, 0.0f));

		asIScriptEngine* SE = Runtime.GetScriptEngine();
		FAngelscriptEngine* Engine = FAngelscriptEngine::TryGetByScriptEngine(SE);
		asIScriptModule* Mod = SE->GetModule("ASWorldCollisionComponentSmoke");
		ASSERT_THAT(IsNotNull(Engine));
		ASSERT_THAT(IsNotNull(Mod));
		if (!Engine || !Mod) return;

		FAngelscriptEngineScope Scope(*Engine, &BlockingActor);

		{
			asIScriptFunction* Fn = Mod->GetFunctionByName("VerifyComponentQueryEntrypointSmoke");
			ASSERT_THAT(IsNotNull(Fn));
			asIScriptContext* Ctx = SE->CreateContext();
			ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
			ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
			ASSERT_THAT(IsTrue(Ctx->SetArgObject(0, QueryBox) >= 0));
			ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_FINISHED), Ctx->Execute()));
			ASSERT_THAT(AreEqual(1, static_cast<int32>(Ctx->GetReturnDWord())));
		}

		{
			asIScriptFunction* Fn = Mod->GetFunctionByName("VerifyNullComponentQueryGuards");
			ASSERT_THAT(IsNotNull(Fn));
			asIScriptContext* Ctx = SE->CreateContext();
			ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
			ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
			ASSERT_THAT(IsTrue(Ctx->SetArgObject(0, BlockingActor.GetWorld()) >= 0));
			ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_FINISHED), Ctx->Execute()));
			ASSERT_THAT(AreEqual(1, static_cast<int32>(Ctx->GetReturnDWord())));
		}
	}

	TEST_METHOD(TraceFunctionLibraryEntrypointSmoke)
	{
		FAngelscriptEngine Runtime;
		if (!StartModule(*TestRunner, Runtime, TEXT("ASWorldCollisionTraceSmoke"), TEXT(R"AS(
			int VerifyTraceFunctionLibraryEntrypointSmoke(UWorld World)
			{
				FHitResult LineHit;
				FHitResult SweepHit;
				TArray<FHitResult> MultiHits;
				TArray<FOverlapResult> Overlaps;

				FCollisionObjectQueryParams ObjectQueryParams;
				ObjectQueryParams.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic);

				const FCollisionShape SweepShape = FCollisionShape::MakeBox(FVector(30.0f, 30.0f, 30.0f));
				const FCollisionShape OverlapShape = FCollisionShape::MakeBox(FVector(45.0f, 45.0f, 45.0f));

				const bool bLineSingle = World.LineTraceSingleByChannel(
					LineHit, FVector(-200.0f, 0.0f, 0.0f), FVector(200.0f, 0.0f, 0.0f), ECollisionChannel::ECC_Visibility);
				const bool bLineMulti = World.LineTraceMultiByChannel(
					MultiHits, FVector(-200.0f, 0.0f, 0.0f), FVector(200.0f, 0.0f, 0.0f), ECollisionChannel::ECC_Visibility);
				const bool bSweep = World.SweepSingleByObjectType(
					SweepHit, FVector(-200.0f, 0.0f, 0.0f), FVector(200.0f, 0.0f, 0.0f), FQuat::Identity, ObjectQueryParams, SweepShape);
				const bool bOverlap = World.OverlapMultiByProfile(
					Overlaps, FVector(0.0f, 150.0f, 0.0f), FQuat::Identity, UCollisionProfile::BlockAllDynamic, OverlapShape);

				return bLineSingle && bLineMulti && bSweep && bOverlap && MultiHits.Num() > 0 && Overlaps.Num() > 0 ? 1 : 0;
			}
		)AS")))
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor& BlockingActor = Spawner.SpawnActor<AActor>();
		AddCollisionBox(BlockingActor, TEXT("WorldCollisionTraceContractBlocker"), FVector(50.0f), FVector::ZeroVector);
		AActor& OverlapActor = Spawner.SpawnActor<AActor>();
		AddCollisionBox(OverlapActor, TEXT("WorldCollisionTraceContractOverlap"), FVector(40.0f), FVector(0.0f, 150.0f, 0.0f));

		asIScriptEngine* SE = Runtime.GetScriptEngine();
		FAngelscriptEngine* Engine = FAngelscriptEngine::TryGetByScriptEngine(SE);
		asIScriptModule* Mod = SE->GetModule("ASWorldCollisionTraceSmoke");
		asIScriptFunction* Fn = Mod ? Mod->GetFunctionByName("VerifyTraceFunctionLibraryEntrypointSmoke") : nullptr;
		ASSERT_THAT(IsNotNull(Engine));
		ASSERT_THAT(IsNotNull(Fn));
		if (!Engine || !Fn) return;

		FAngelscriptEngineScope Scope(*Engine, &BlockingActor);
		asIScriptContext* Ctx = SE->CreateContext();
		ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
		ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
		ASSERT_THAT(IsTrue(Ctx->SetArgObject(0, BlockingActor.GetWorld()) >= 0));
		ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_FINISHED), Ctx->Execute()));
		ASSERT_THAT(AreEqual(1, static_cast<int32>(Ctx->GetReturnDWord())));
	}
};
}
#endif
