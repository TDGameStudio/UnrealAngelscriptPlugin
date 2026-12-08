#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Engine/EngineTypes.h"
#include "UObject/UObjectGlobals.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace PhysicsValueHarnessCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using namespace AngelscriptTestPropertyPaths;
struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
    FFunctionInvoker(FAutomationTestBase& Test,UObject* Object,FName Name)
        :FBoundValueUFunctionInvoker(Test,Object,*Name.ToString()){}
};
TEST_CLASS_WITH_FLAGS(PhysicsValueHarnessCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	TEST_METHOD(CollisionResponseContainerOperations)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_ResponseContainer"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsResponseContainer.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UCoveragePhysicsResponseContainerHarness : UObject
			{
				UPROPERTY()
				bool PerChannelResponsesRoundTripped = false;

				UPROPERTY()
				bool AllChannelResponsesRoundTripped = false;

				UPROPERTY()
				bool ReplaceResponsesRoundTripped = false;

				UPROPERTY()
				bool MinResponseContainerCreated = false;

				UPROPERTY()
				bool ResponseParamsConstructed = false;

				UFUNCTION()
				int Run()
				{
					FCollisionResponseContainer Responses(ECollisionResponse::ECR_Ignore);
					bool bSetVisibility = Responses.SetResponse(ECollisionChannel::ECC_Visibility, ECollisionResponse::ECR_Block);
					bool bSetCamera = Responses.SetResponse(ECollisionChannel::ECC_Camera, ECollisionResponse::ECR_Overlap);
					PerChannelResponsesRoundTripped =
						bSetVisibility
						&& bSetCamera
						&& Responses.GetResponse(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Block
						&& Responses.GetResponse(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Overlap
						&& Responses.GetResponse(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Ignore;

					bool bSetAllChannels = Responses.SetAllChannels(ECollisionResponse::ECR_Block);
					AllChannelResponsesRoundTripped =
						bSetAllChannels
						&& Responses.GetResponse(ECollisionChannel::ECC_WorldStatic) == ECollisionResponse::ECR_Block
						&& Responses.GetResponse(ECollisionChannel::ECC_WorldDynamic) == ECollisionResponse::ECR_Block
						&& Responses.GetResponse(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Block;

					bool bReplacedChannels = Responses.ReplaceChannels(ECollisionResponse::ECR_Block, ECollisionResponse::ECR_Ignore);
					ReplaceResponsesRoundTripped =
						bReplacedChannels
						&& Responses.GetResponse(ECollisionChannel::ECC_WorldStatic) == ECollisionResponse::ECR_Ignore
						&& Responses.GetResponse(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Ignore
						&& Responses.GetResponse(ECollisionChannel::ECC_Camera) == ECollisionResponse::ECR_Ignore;

					FCollisionResponseContainer OtherResponses(ECollisionResponse::ECR_Overlap);
					FCollisionResponseContainer MinResponses = FCollisionResponseContainer::CreateMinContainer(Responses, OtherResponses);
					MinResponseContainerCreated =
						MinResponses.GetResponse(ECollisionChannel::ECC_Pawn) == ECollisionResponse::ECR_Ignore
						&& MinResponses.GetResponse(ECollisionChannel::ECC_Visibility) == ECollisionResponse::ECR_Ignore;

					FCollisionResponseParams ResponseParams(Responses);
					ResponseParamsConstructed = true;

					return PerChannelResponsesRoundTripped
						&& AllChannelResponsesRoundTripped
						&& ReplaceResponsesRoundTripped
						&& MinResponseContainerCreated
						&& ResponseParamsConstructed ? 1 : 0;
				}
			}
			)AS")),
			TEXT("UCoveragePhysicsResponseContainerHarness"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Collision response container harness should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UObject* Harness = NewObject<UObject>(GetTransientPackage(), ScriptClass);
		ASSERT_THAT(IsNotNull(Harness, TEXT("Collision response container harness should instantiate")));
		if (Harness == nullptr)
		{
			return;
		}

		FFunctionInvoker Invoker(*TestRunner, Harness, FName(TEXT("Run")));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("Collision response container Run function should resolve")));
		if (!Invoker.IsValid())
		{
			return;
		}

		const int32 Result = Invoker.CallAndReturn<int32>(INDEX_NONE);
		ASSERT_THAT(AreEqual(1, Result, TEXT("AS should mutate collision response containers and construct response params")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("PerChannelResponsesRoundTripped"), true, TEXT("Per-channel collision responses should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("AllChannelResponsesRoundTripped"), true, TEXT("All-channel response mutation should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("ReplaceResponsesRoundTripped"), true, TEXT("Response replacement should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("MinResponseContainerCreated"), true, TEXT("Minimum response container should be constructible from AS"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("ResponseParamsConstructed"), true, TEXT("Collision response params should be constructible from a response container"))));
	}

	TEST_METHOD(CollisionObjectQueryInitTypes)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_ObjectQueryInitTypes"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsObjectQueryInitTypes.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UCoveragePhysicsObjectQueryHarness : UObject
			{
				UPROPERTY()
				bool InitTypesRoundTripped = false;

				UPROPERTY()
				bool ChannelConstructorRoundTripped = false;

				UPROPERTY()
				bool ManualBitfieldRoundTripped = false;

				UPROPERTY()
				bool InvalidTraceChannelRejected = false;

				UFUNCTION()
				int Run()
				{
					FCollisionObjectQueryParams AllObjects(ECollisionObjectQueryInitType::AllObjects);
					FCollisionObjectQueryParams StaticObjects(ECollisionObjectQueryInitType::AllStaticObjects);
					FCollisionObjectQueryParams DynamicObjects(ECollisionObjectQueryInitType::AllDynamicObjects);
					InitTypesRoundTripped =
						AllObjects.IsValid()
						&& StaticObjects.IsValid()
						&& DynamicObjects.IsValid()
						&& AllObjects.GetQueryBitfield64() != 0
						&& StaticObjects.GetQueryBitfield64() != 0
						&& DynamicObjects.GetQueryBitfield64() != 0;

					ChannelConstructorRoundTripped =
						FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_PhysicsBody)
						&& FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_Pawn);

					FCollisionObjectQueryParams ManualObjects;
					ManualObjects.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldStatic);
					ManualObjects.AddObjectTypesToQuery(ECollisionChannel::ECC_WorldDynamic);
					ManualObjects.AddObjectTypesToQuery(ECollisionChannel::ECC_PhysicsBody);
					int64 SnapshotBitfield = ManualObjects.GetObjectTypesToQuery();
					ManualObjects.RemoveObjectTypesToQuery(ECollisionChannel::ECC_PhysicsBody);
					ManualObjects.SetObjectTypesToQuery(SnapshotBitfield);
					ManualObjects.IgnoreMask = 7;
					ManualBitfieldRoundTripped =
						ManualObjects.IsValid()
						&& ManualObjects.GetObjectTypesToQuery() == SnapshotBitfield
						&& ManualObjects.GetQueryBitfield64() != 0
						&& ManualObjects.IgnoreMask == 7;

					InvalidTraceChannelRejected =
						!FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_Visibility)
						&& !FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::ECC_Camera);

					return InitTypesRoundTripped
						&& ChannelConstructorRoundTripped
						&& ManualBitfieldRoundTripped
						&& InvalidTraceChannelRejected ? 1 : 0;
				}
			}
			)AS")),
			TEXT("UCoveragePhysicsObjectQueryHarness"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Collision object query harness should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UObject* Harness = NewObject<UObject>(GetTransientPackage(), ScriptClass);
		ASSERT_THAT(IsNotNull(Harness, TEXT("Collision object query harness should instantiate")));
		if (Harness == nullptr)
		{
			return;
		}

		FFunctionInvoker Invoker(*TestRunner, Harness, FName(TEXT("Run")));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("Collision object query Run function should resolve")));
		if (!Invoker.IsValid())
		{
			return;
		}

		const int32 Result = Invoker.CallAndReturn<int32>(INDEX_NONE);
		ASSERT_THAT(AreEqual(1, Result, TEXT("AS should construct object query params from init types and channels")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("InitTypesRoundTripped"), true, TEXT("Object query init types should create valid filters"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("ChannelConstructorRoundTripped"), true, TEXT("Object query channel constructor should accept object channels"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("ManualBitfieldRoundTripped"), true, TEXT("Object query bitfield mutation should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("InvalidTraceChannelRejected"), true, TEXT("Object query validation should reject trace-only channels"))));
	}

	TEST_METHOD(HitResultExtendedAccessors)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoveragePhysics_HitResultExtended"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragePhysicsHitResultExtended.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UCoveragePhysicsHitResultExtendedHarness : UObject
			{
				UPROPERTY()
				bool HitResultIndexFieldsRoundTripped = false;

				UPROPERTY()
				bool HitResultTraceRangeRoundTripped = false;

				UPROPERTY()
				bool HitResultPenetrationRoundTripped = false;

				UPROPERTY()
				bool HitResultResetClearedState = false;

				UFUNCTION()
				int Run()
				{
					FHitResult Hit(FVector(-10.0f, 0.0f, 0.0f), FVector(10.0f, 0.0f, 0.0f));
					Hit.SetBlockingHit(true);
					Hit.SetbStartPenetrating(true);
					Hit.PenetrationDepth = 4.5f;
					Hit.FaceIndex = 7;
					Hit.ElementIndex = 2;
					Hit.Item = 3;
					Hit.MyItem = 4;
					Hit.BoneName = FName("CoverageBone");
					Hit.MyBoneName = FName("CoverageMyBone");
					Hit.TraceStart = FVector(-20.0f, 1.0f, 2.0f);
					Hit.TraceEnd = FVector(30.0f, 3.0f, 4.0f);

					HitResultIndexFieldsRoundTripped =
						Hit.FaceIndex == 7
						&& Hit.ElementIndex == 2
						&& Hit.Item == 3
						&& Hit.MyItem == 4
						&& Hit.BoneName == FName("CoverageBone")
						&& Hit.MyBoneName == FName("CoverageMyBone");

					HitResultTraceRangeRoundTripped =
						Hit.TraceStart.Equals(FVector(-20.0f, 1.0f, 2.0f), 0.01f)
						&& Hit.TraceEnd.Equals(FVector(30.0f, 3.0f, 4.0f), 0.01f);

					HitResultPenetrationRoundTripped =
						Hit.GetbBlockingHit()
						&& Hit.GetbStartPenetrating()
						&& Hit.PenetrationDepth > 4.49f
						&& Hit.PenetrationDepth < 4.51f;

					Hit.Reset();
					HitResultResetClearedState =
						!Hit.GetbBlockingHit()
						&& !Hit.GetbStartPenetrating()
						&& Hit.Time > 0.99f;

					return HitResultIndexFieldsRoundTripped
						&& HitResultTraceRangeRoundTripped
						&& HitResultPenetrationRoundTripped
						&& HitResultResetClearedState ? 1 : 0;
				}
			}
			)AS")),
			TEXT("UCoveragePhysicsHitResultExtendedHarness"));

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("HitResult extended harness should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UObject* Harness = NewObject<UObject>(GetTransientPackage(), ScriptClass);
		ASSERT_THAT(IsNotNull(Harness, TEXT("HitResult extended harness should instantiate")));
		if (Harness == nullptr)
		{
			return;
		}

		FFunctionInvoker Invoker(*TestRunner, Harness, FName(TEXT("Run")));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("HitResult extended Run function should resolve")));
		if (!Invoker.IsValid())
		{
			return;
		}

		const int32 Result = Invoker.CallAndReturn<int32>(INDEX_NONE);
		ASSERT_THAT(AreEqual(1, Result, TEXT("AS should access extended HitResult fields and reset helpers")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("HitResultIndexFieldsRoundTripped"), true, TEXT("HitResult face/item/bone fields should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("HitResultTraceRangeRoundTripped"), true, TEXT("HitResult trace start/end should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("HitResultPenetrationRoundTripped"), true, TEXT("HitResult penetration fields should round-trip"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Harness, TEXT("HitResultResetClearedState"), true, TEXT("HitResult Reset should clear script-visible hit flags"))));
	}
};
}
#endif
