// Migrated from Legacy/FunctionLibraries/AngelscriptHitResultFunctionLibraryTests.cpp (1 method).
#include "BindTestHarness.h"
#include "Bindings/RuntimeFunctionLibraryTestUtils.h"
#include "Game/HeadlessGameWorld.h"
#include "Components/BoxComponent.h"
#include "Engine/HitResult.h"
#include "GameFramework/Actor.h"
#include "Misc/ScopeExit.h"

#if WITH_ANGELSCRIPT_TESTS
namespace RuntimeHitResultFunctionLibraryTestsPrivate
{
struct FHitResultFixture : ::AngelscriptBindTest::FBindTestFixtureBase
{
	void Accessors()
	{
		::AngelscriptBindTest::FRuntimeTestModule Mod(*TestRunner, TEXT("ASHitResult_Accessors"), TEXT(R"AS(
			int PopulateHitResult(FHitResult& OutHit, AActor ExpectedActor, UPrimitiveComponent ExpectedComponent)
			{
				int MismatchMask = 0;
				if (OutHit.GetbBlockingHit()) MismatchMask |= 1;
				if (OutHit.GetbStartPenetrating()) MismatchMask |= 2;

				OutHit.SetActor(ExpectedActor);
				if (!IsValid(OutHit.GetActor())) MismatchMask |= 4;

				OutHit.SetComponent(ExpectedComponent);
				if (!IsValid(OutHit.GetActor())) MismatchMask |= 8;
				if (!IsValid(OutHit.GetComponent())) MismatchMask |= 16;

				OutHit.SetBlockingHit(true);
				if (!OutHit.GetbBlockingHit()) MismatchMask |= 32;

				OutHit.SetbBlockingHit(false);
				if (OutHit.GetbBlockingHit()) MismatchMask |= 64;

				OutHit.SetbStartPenetrating(true);
				if (!OutHit.GetbStartPenetrating()) MismatchMask |= 128;
				return MismatchMask;
			}

			int ResetHitResult(FHitResult& Hit)
			{
				int MismatchMask = 0;
				Hit.Reset();
				if (Hit.GetbBlockingHit()) MismatchMask |= 1;
				if (Hit.GetbStartPenetrating()) MismatchMask |= 2;
				return MismatchMask;
			}
		)AS"));
		if (!Mod.IsValid()) return;

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor& TestActor = Spawner.SpawnActor<AActor>();
		UBoxComponent* Box = NewObject<UBoxComponent>(&TestActor, TEXT("HitResultTestComponent"));
		ASSERT_THAT(IsNotNull(Box));
		TestActor.AddInstanceComponent(Box);
		TestActor.SetRootComponent(Box);
		Box->RegisterComponent();
		Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Box->SetBoxExtent(FVector(20.0f, 20.0f, 20.0f));
		Box->SetWorldLocation(FVector(25.0f, 0.0f, 0.0f));

		FHitResult ScriptHit(FVector::ZeroVector, FVector::ForwardVector);
		ASSERT_THAT(IsNull(ScriptHit.GetActor()));
		ASSERT_THAT(IsNull(ScriptHit.GetComponent()));
		ASSERT_THAT(IsFalse(ScriptHit.bBlockingHit));
		ASSERT_THAT(IsFalse(ScriptHit.bStartPenetrating));

		{
			asIScriptFunction* Fn = Mod.FindFunction(TEXT("int PopulateHitResult(FHitResult&, AActor, UPrimitiveComponent)"));
			ASSERT_THAT(IsNotNull(Fn));
			if (!Fn) return;
			FAngelscriptEngineScope Scope(*Mod.GetRuntimeEngine());
			asIScriptContext* Ctx = Mod.GetEngine()->CreateContext();
			ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
			ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
			ASSERT_THAT(IsTrue(Ctx->SetArgAddress(0, &ScriptHit) >= 0));
			ASSERT_THAT(IsTrue(Ctx->SetArgObject(1, &TestActor) >= 0));
			ASSERT_THAT(IsTrue(Ctx->SetArgObject(2, Box) >= 0));
			ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_FINISHED), Ctx->Execute()));
			ASSERT_THAT(AreEqual(0, static_cast<int32>(Ctx->GetReturnDWord())));
			ASSERT_THAT(AreEqual(&TestActor, ScriptHit.GetActor()));
			ASSERT_THAT(AreEqual(static_cast<UPrimitiveComponent*>(Box), ScriptHit.GetComponent()));
			ASSERT_THAT(IsFalse(ScriptHit.bBlockingHit));
			ASSERT_THAT(IsTrue(ScriptHit.bStartPenetrating));
		}

		{
			asIScriptFunction* Fn = Mod.FindFunction(TEXT("int ResetHitResult(FHitResult&)"));
			ASSERT_THAT(IsNotNull(Fn));
			if (!Fn) return;
			FAngelscriptEngineScope Scope(*Mod.GetRuntimeEngine());
			asIScriptContext* Ctx = Mod.GetEngine()->CreateContext();
			ON_SCOPE_EXIT { if (Ctx) Ctx->Release(); };
			ASSERT_THAT(IsTrue(Ctx->Prepare(Fn) >= 0));
			ASSERT_THAT(IsTrue(Ctx->SetArgAddress(0, &ScriptHit) >= 0));
			ASSERT_THAT(AreEqual(static_cast<int>(asEXECUTION_FINISHED), Ctx->Execute()));
			ASSERT_THAT(AreEqual(0, static_cast<int32>(Ctx->GetReturnDWord())));
			ASSERT_THAT(IsNull(ScriptHit.GetActor()));
			ASSERT_THAT(IsNull(ScriptHit.GetComponent()));
			ASSERT_THAT(IsFalse(ScriptHit.bBlockingHit));
			ASSERT_THAT(IsFalse(ScriptHit.bStartPenetrating));
		}
	}
};
}

TEST_CASE("AngelscriptGame.FunctionLibraries.HitResult.Accessors", "[Game][FunctionLibraries]")
{
	RuntimeHitResultFunctionLibraryTestsPrivate::FHitResultFixture F; F.Accessors();
}
#endif
