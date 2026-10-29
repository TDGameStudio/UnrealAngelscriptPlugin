#include "CQTest.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace
{
    struct FArrayCoverageWorld
    {
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World = nullptr;
        bool Create()
        {
            if (!GEngine) return false;
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASArrayCoverage_")
                + FGuid::NewGuid().ToString(EGuidFormats::Digits))), GetTransientPackage());
            World = Instance->GetWorld();
            if (!World) return false;
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if (!World->SetGameMode(URL)) return false;
            World->InitializeActorsForPlay(URL);
            return World->AreActorsInitialized();
        }
        ~FArrayCoverageWorld()
        {
            if (!World) return;
            if (World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if (!World->bIsTearingDown) World->BeginTearingDown();
            if (Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World);
            World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };
}

TEST_CLASS_WITH_FLAGS(ArrayCoverage, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp,
    // TArrayUObjectReferences. Preserve the complete BeginPlay body and results.
    TEST_METHOD(TArrayUObjectReferences)
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
            / TEXT("AgentTemp/ue-integration/restored-actor-arrays") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeArrayActorRefsActor : AActor
			{
				UPROPERTY()
				TArray<AActor> ActorReferences;

				UPROPERTY()
				int ActorCount;

				UPROPERTY()
				bool bContainsSelf;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Add self to array
					ActorReferences.Add(this);
					
					// Spawn and add some child actors
					AActor Child1 = SpawnActor(AActor::StaticClass(), FVector::ZeroVector);
					AActor Child2 = SpawnActor(AActor::StaticClass(), FVector(100, 0, 0));
					
					ActorReferences.Add(Child1);
					ActorReferences.Add(Child2);
					
					ActorCount = ActorReferences.Num();
					
					// Test Contains
					bContainsSelf = ActorReferences.Contains(this);
					
					// Test FindIndex
					int SelfIndex = ActorReferences.FindIndex(this);
					if (SelfIndex != 0)
					{
						ActorCount = -1;  // Signal error
					}
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("ActorArray.as")))));
        FAngelscriptRuntimeStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASActorArray_") + Id;
        FAngelscriptRuntime Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeArrayActorRefsActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor = Fixture.World->SpawnActor<AActor>(Class, FTransform::Identity);
        ASSERT_THAT(IsNotNull(Actor)); ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay()));
        Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* Count = FindFProperty<FIntProperty>(Class, TEXT("ActorCount"));
        const auto* ContainsSelf = FindFProperty<FBoolProperty>(Class, TEXT("bContainsSelf"));
        const auto* References = FindFProperty<FArrayProperty>(Class, TEXT("ActorReferences"));
        ASSERT_THAT(IsNotNull(Count)); ASSERT_THAT(IsNotNull(ContainsSelf)); ASSERT_THAT(IsNotNull(References));
        ASSERT_THAT(AreEqual(3, Count->GetPropertyValue_InContainer(Actor)));
        ASSERT_THAT(IsTrue(ContainsSelf->GetPropertyValue_InContainer(Actor)));
        FScriptArrayHelper Values(References, References->ContainerPtrToValuePtr<void>(Actor));
        ASSERT_THAT(AreEqual(3, Values.Num()));
        const auto* Element = CastField<FObjectPropertyBase>(References->Inner); ASSERT_THAT(IsNotNull(Element));
        ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), Element->GetObjectPropertyValue(Values.GetRawPtr(0))));
        AActor* First = Cast<AActor>(Element->GetObjectPropertyValue(Values.GetRawPtr(1)));
        AActor* Second = Cast<AActor>(Element->GetObjectPropertyValue(Values.GetRawPtr(2)));
        ASSERT_THAT(IsNotNull(First)); ASSERT_THAT(IsNotNull(Second)); ASSERT_THAT(IsTrue(First != Second));
        ASSERT_THAT(AreEqual(Fixture.World, First->GetWorld())); ASSERT_THAT(AreEqual(Fixture.World, Second->GetWorld()));
    }
};
#endif
