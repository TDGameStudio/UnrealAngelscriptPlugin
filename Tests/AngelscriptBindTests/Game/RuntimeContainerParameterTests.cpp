#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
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
#include "UObject/EnumProperty.h"
#include "UObject/StructOnScope.h"
#include "ClassGenerator/ASStruct.h"
#include "as_objecttype.h"
#include "as_property.h"
#include "as_value_operations.h"

#if WITH_ANGELSCRIPT_TESTS
namespace
{
    struct FContainerParameterFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-container-parameters")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write container parameter script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASContainerParameters_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing container parameter Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASContainerParameters_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing container parameter World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set container parameter GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FContainerParameterFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };
}
struct FBindFixture_RuntimeContainerParameterTests_ContainerParameters_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ContainerParameters = FBindFixture_RuntimeContainerParameterTests_ContainerParameters_0;

    void CheckInt(UObject* Actor,const TCHAR* Name,int32 Expected)
    { const auto* P=FindFProperty<FIntProperty>(Actor->GetClass(),Name); ASSERT_THAT(IsNotNull(P)); ASSERT_THAT(AreEqual(Expected,P->GetPropertyValue_InContainer(Actor),Name)); }
    void CheckBool(UObject* Actor,const TCHAR* Name,bool Expected)
    { const auto* P=FindFProperty<FBoolProperty>(Actor->GetClass(),Name); ASSERT_THAT(IsNotNull(P)); ASSERT_THAT(AreEqual(Expected,P->GetPropertyValue_InContainer(Actor),Name)); }
    void CheckReadOnlyRejection(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
    {
        FContainerParameterFixture Fixture; const bool Started=Fixture.Start(Source,Filename,ClassName);
        ASSERT_THAT(IsFalse(Started)); ASSERT_THAT(IsTrue(Fixture.Runtime.GetState()==EAngelscriptRuntimeState::Failed,*Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(Filename),*Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT(":unresolved-member-call:Add")),*Fixture.Error));
        ASSERT_THAT(AreEqual(0,Fixture.Runtime.GetPublishedModuleCount()));
        ASSERT_THAT(IsNull(Fixture.Runtime.FindScriptClass(ClassName))); ASSERT_THAT(IsNull(Fixture.Runtime.GetScriptEngine()));
    }
    // Original full script and observations from AngelscriptCoverageContainerParameterTests.cpp::TMapAsParameter.
    void TMapAsParameter()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageContainerParamTMapActor : AActor
			{
				UPROPERTY()
				int ResultByValue;

				UPROPERTY()
				int ResultByIn;

				UPROPERTY()
				int ResultByOut;

				UPROPERTY()
				int ResultByInout;

				UPROPERTY()
				int OriginalSize;

				// Pass by value (copy)
				int CountByValue(TMap<int, FString> Map)
				{
					Print("=== CountByValue ===");
					int Count = Map.Num();
					Print("Local map count: " + Count);
					return Count;
				}

				// Pass by const reference (&in) - read-only
				int CountByIn(const TMap<int, FString>&in Map)
				{
					Print("=== CountByIn ===");
					int Count = Map.Num();
					// Cannot modify (const)
					Print("Count: " + Count);
					return Count;
				}

				// Out parameter - function fills it
				void FillOut(TMap<int, FString>&out Result)
				{
					Print("=== FillOut ===");
					Result.Add(100, "Hundred");
					Result.Add(200, "TwoHundred");
					Result.Add(300, "ThreeHundred");
					Print("Filled with " + Result.Num() + " entries");
				}

				// Pass by reference (can modify)
				void ModifyByInout(TMap<int, FString>&inout Map)
				{
					Print("=== ModifyByInout ===");
					Print("Before: " + Map.Num());
					Map.Add(888, "Modified");
					Print("After: " + Map.Num());
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("=== TMap as Parameter Test ===");

					// Test by value
					TMap<int, FString> Values;
					Values.Add(1, "One");
					Values.Add(2, "Two");
					Values.Add(3, "Three");
					OriginalSize = Values.Num();
					ResultByValue = CountByValue(Values);
					// Original should be unchanged
					Print("Original map after by-value call: " + Values.Num());

					// Test by const reference (&in)
					ResultByIn = CountByIn(Values);

					// Test out parameter
					TMap<int, FString> OutMap;
					FillOut(OutMap);
					ResultByOut = OutMap.Num();

					// Test inout parameter
					TMap<int, FString> InoutMap;
					InoutMap.Add(10, "Ten");
					InoutMap.Add(20, "Twenty");
					ModifyByInout(InoutMap);
					ResultByInout = InoutMap.Num();
				}
			}
			)AS");
        FContainerParameterFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("TMapAsParameter.as"),TEXT("ACoverageContainerParamTMapActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckInt(Fixture.Actor,TEXT("ResultByValue"),3);
        CheckInt(Fixture.Actor,TEXT("ResultByIn"),3);
        CheckInt(Fixture.Actor,TEXT("ResultByOut"),3);
        CheckInt(Fixture.Actor,TEXT("ResultByInout"),3);
        CheckInt(Fixture.Actor,TEXT("OriginalSize"),3);
    }
    void TMapAsParameterRejectsByValueMutation()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageContainerParamTMapByValueMutationActor : AActor
			{
				int MutateByValue(TMap<int, FString> Map)
				{
					Map.Add(1, "One");
					return Map.Num();
				}
			}
			)AS");
        CheckReadOnlyRejection(Source,TEXT("TMapAsParameterRejectsByValueMutation.as"),TEXT("ACoverageContainerParamTMapByValueMutationActor"));
    }
    // Original full script and observations from AngelscriptCoverageContainerParameterTests.cpp::TSetAsParameter.
    void TSetAsParameter()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageContainerParamTSetActor : AActor
			{
				UPROPERTY()
				int ResultByValue;

				UPROPERTY()
				int ResultByIn;

				UPROPERTY()
				int ResultByOut;

				UPROPERTY()
				int ResultByInout;

				UPROPERTY()
				int OriginalSize;

				// Pass by value (copy)
				int CountByValue(TSet<int> Set)
				{
					Print("=== CountByValue ===");
					int Count = Set.Num();
					Print("Local set count: " + Count);
					return Count;
				}

				// Pass by const reference (&in) - read-only
				int CountByIn(const TSet<int>&in Set)
				{
					Print("=== CountByIn ===");
					int Count = Set.Num();
					Print("Count: " + Count);
					return Count;
				}

				// Out parameter - function fills it
				void FillOut(TSet<int>&out Result)
				{
					Print("=== FillOut ===");
					Result.Add(100);
					Result.Add(200);
					Result.Add(300);
					Print("Filled with " + Result.Num() + " elements");
				}

				// Pass by reference (can modify)
				void ModifyByInout(TSet<int>&inout Set)
				{
					Print("=== ModifyByInout ===");
					Print("Before: " + Set.Num());
					Set.Add(888);
					Print("After: " + Set.Num());
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("=== TSet as Parameter Test ===");

					// Test by value
					TSet<int> Values;
					Values.Add(1);
					Values.Add(2);
					Values.Add(3);
					OriginalSize = Values.Num();
					ResultByValue = CountByValue(Values);
					// Original should be unchanged
					Print("Original set after by-value call: " + Values.Num());

					// Test by const reference (&in)
					ResultByIn = CountByIn(Values);

					// Test out parameter
					TSet<int> OutSet;
					FillOut(OutSet);
					ResultByOut = OutSet.Num();

					// Test inout parameter
					TSet<int> InoutSet;
					InoutSet.Add(10);
					InoutSet.Add(20);
					ModifyByInout(InoutSet);
					ResultByInout = InoutSet.Num();
				}
			}
			)AS");
        FContainerParameterFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("TSetAsParameter.as"),TEXT("ACoverageContainerParamTSetActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckInt(Fixture.Actor,TEXT("ResultByValue"),3);
        CheckInt(Fixture.Actor,TEXT("ResultByIn"),3);
        CheckInt(Fixture.Actor,TEXT("ResultByOut"),3);
        CheckInt(Fixture.Actor,TEXT("ResultByInout"),3);
        CheckInt(Fixture.Actor,TEXT("OriginalSize"),3);
    }
    void TSetAsParameterRejectsByValueMutation()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageContainerParamTSetByValueMutationActor : AActor
			{
				int MutateByValue(TSet<int> Set)
				{
					Set.Add(1);
					return Set.Num();
				}
			}
			)AS");
        CheckReadOnlyRejection(Source,TEXT("TSetAsParameterRejectsByValueMutation.as"),TEXT("ACoverageContainerParamTSetByValueMutationActor"));
    }
    // Original full script and observations from AngelscriptCoverageContainerParameterTests.cpp::TSetAsReturnValue.
    void TSetAsReturnValue()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageContainerReturnTSetActor : AActor
			{
				UPROPERTY()
				int SetSize;

				UPROPERTY()
				bool bContains100;

				UPROPERTY()
				bool bContains200;

				// Return TSet
				TSet<int> MakeSet()
				{
					Print("=== MakeSet ===");
					TSet<int> Result;
					Result.Add(100);
					Result.Add(200);
					Result.Add(300);
					Print("Created set with " + Result.Num() + " elements");
					return Result;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("=== TSet as Return Value Test ===");

					TSet<int> MySet = MakeSet();
					SetSize = MySet.Num();
					bContains100 = MySet.Contains(100);
					bContains200 = MySet.Contains(200);

					Print("Received set size: " + SetSize);
					Print("Contains 100: " + bContains100);
					Print("Contains 200: " + bContains200);
				}
			}
			)AS");
        FContainerParameterFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("TSetAsReturnValue.as"),TEXT("ACoverageContainerReturnTSetActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckInt(Fixture.Actor,TEXT("SetSize"),3);
        CheckBool(Fixture.Actor,TEXT("bContains100"),true);
        CheckBool(Fixture.Actor,TEXT("bContains200"),true);
    }
    // Original full script and observations from AngelscriptCoverageContainerParameterTests.cpp::MixedContainerParameters.
    void MixedContainerParameters()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageContainerParamMixedActor : AActor
			{
				UPROPERTY()
				int ResultSize;

				// Function taking multiple container types
				int ProcessMultipleContainers(
					const TArray<int>&in Arr,
					const TMap<int, FString>&in Map,
					const TSet<int>&in Set)
				{
					Print("=== ProcessMultipleContainers ===");
					Print("Array size: " + Arr.Num());
					Print("Map size: " + Map.Num());
					Print("Set size: " + Set.Num());
					return Arr.Num() + Map.Num() + Set.Num();
				}

				// Function returning different containers based on input
				TArray<int> SetToArray(const TSet<int>&in InputSet)
				{
					Print("=== SetToArray ===");
					TArray<int> Result;
					for (int Val : InputSet)
					{
						Result.Add(Val);
					}
					Print("Converted " + InputSet.Num() + " elements to array");
					return Result;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("=== Mixed Container Parameters Test ===");

					TArray<int> MyArray;
					MyArray.Add(1);
					MyArray.Add(2);

					TMap<int, FString> MyMap;
					MyMap.Add(1, "One");
					MyMap.Add(2, "Two");
					MyMap.Add(3, "Three");

					TSet<int> MySet;
					MySet.Add(10);
					MySet.Add(20);

					ResultSize = ProcessMultipleContainers(MyArray, MyMap, MySet);

					// Test conversion
					TSet<int> ConvertSet;
					ConvertSet.Add(100);
					ConvertSet.Add(200);
					TArray<int> ConvertedArray = SetToArray(ConvertSet);
					Print("Converted array size: " + ConvertedArray.Num());
				}
			}
			)AS");
        FContainerParameterFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("MixedContainerParameters.as"),TEXT("ACoverageContainerParamMixedActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckInt(Fixture.Actor,TEXT("ResultSize"),7);
    }
};

TEST_CASE("AngelscriptBind.Game.ContainerParameters.TMapAsParameter", "[Game][ContainerParameters]")
{
	FBindFixture_RuntimeContainerParameterTests_ContainerParameters_0 FixtureInstance;
	FixtureInstance.TMapAsParameter();
}
TEST_CASE("AngelscriptBind.Game.ContainerParameters.TMapAsParameterRejectsByValueMutation", "[Game][ContainerParameters]")
{
	FBindFixture_RuntimeContainerParameterTests_ContainerParameters_0 FixtureInstance;
	FixtureInstance.TMapAsParameterRejectsByValueMutation();
}
TEST_CASE("AngelscriptBind.Game.ContainerParameters.TSetAsParameter", "[Game][ContainerParameters]")
{
	FBindFixture_RuntimeContainerParameterTests_ContainerParameters_0 FixtureInstance;
	FixtureInstance.TSetAsParameter();
}
TEST_CASE("AngelscriptBind.Game.ContainerParameters.TSetAsParameterRejectsByValueMutation", "[Game][ContainerParameters]")
{
	FBindFixture_RuntimeContainerParameterTests_ContainerParameters_0 FixtureInstance;
	FixtureInstance.TSetAsParameterRejectsByValueMutation();
}
TEST_CASE("AngelscriptBind.Game.ContainerParameters.TSetAsReturnValue", "[Game][ContainerParameters]")
{
	FBindFixture_RuntimeContainerParameterTests_ContainerParameters_0 FixtureInstance;
	FixtureInstance.TSetAsReturnValue();
}
TEST_CASE("AngelscriptBind.Game.ContainerParameters.MixedContainerParameters", "[Game][ContainerParameters]")
{
	FBindFixture_RuntimeContainerParameterTests_ContainerParameters_0 FixtureInstance;
	FixtureInstance.MixedContainerParameters();
}

#endif
