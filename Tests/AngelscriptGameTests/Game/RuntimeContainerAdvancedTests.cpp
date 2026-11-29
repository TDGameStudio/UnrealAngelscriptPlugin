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
    struct FContainerAdvancedFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-container-advanced")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write advanced container script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASContainerAdvanced_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing advanced container Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASContainerAdvanced_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing advanced container World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set advanced container GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FContainerAdvancedFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };
}
struct FBindFixture_RuntimeContainerAdvancedTests_ContainerAdvanced_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ContainerAdvanced = FBindFixture_RuntimeContainerAdvancedTests_ContainerAdvanced_0;

    void CheckInt(UObject* Actor,const TCHAR* Name,int32 Expected)
    {
        ASSERT_THAT(IsNotNull(Actor)); if(!Actor) return;
        const auto* Property=FindFProperty<FIntProperty>(Actor->GetClass(),Name);
        ASSERT_THAT(IsNotNull(Property)); if(!Property) return;
        ASSERT_THAT(AreEqual(Expected,Property->GetPropertyValue_InContainer(Actor),Name));
    }
    // Original full script and observations: AngelscriptCoverageContainerAdvancedTests.cpp::ContainerAsParameter.
    void ContainerAsParameter()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageContainerParameterActor : AActor
			{
				UPROPERTY()
				int ResultByValue;

				UPROPERTY()
				int ResultByRef;

				UPROPERTY()
				int ResultByOut;

				// Pass by value (copy)
				int SumByValue(TArray<int> Arr)
				{
					Print("=== SumByValue ===");
					int Sum = 0;
					for (int Val : Arr)
						Sum += Val;
					Print("Sum: " + Sum);
					return Sum;
				}

				// Pass by reference (can modify)
				void ModifyByRef(TArray<int>&inout Arr)
				{
					Print("=== ModifyByRef ===");
					Print("Before: " + Arr.Num());
					Arr.Add(999);
					Print("After: " + Arr.Num());
				}

				// Out parameter
				void FillOut(TArray<int>&out Result)
				{
					Print("=== FillOut ===");
					Result.Add(100);
					Result.Add(200);
					Result.Add(300);
					Print("Filled with " + Result.Num() + " elements");
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("=== Container as Parameter Test ===");

					// Test by value
					TArray<int> Values;
					Values.Add(1);
					Values.Add(2);
					Values.Add(3);
					ResultByValue = SumByValue(Values);
					Print("Original array still: " + Values.Num());

					// Test by reference
					TArray<int> RefArray;
					RefArray.Add(10);
					RefArray.Add(20);
					ModifyByRef(RefArray);
					ResultByRef = RefArray.Num();

					// Test out parameter
					TArray<int> OutArray;
					FillOut(OutArray);
					ResultByOut = OutArray.Num();
				}
			}
			)AS");
        FContainerAdvancedFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("ContainerAsParameter.as"),TEXT("ACoverageContainerParameterActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); if(!Started) return;
        CheckInt(Fixture.Actor,TEXT("ResultByValue"),6);
        CheckInt(Fixture.Actor,TEXT("ResultByRef"),3);
        CheckInt(Fixture.Actor,TEXT("ResultByOut"),3);
    }
    // Original full script and observations: AngelscriptCoverageContainerAdvancedTests.cpp::ContainerAsReturnValue.
    void ContainerAsReturnValue()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageContainerReturnActor : AActor
			{
				UPROPERTY()
				int ArraySize;

				UPROPERTY()
				int MapSize;

				// Return TArray
				TArray<int> MakeArray()
				{
					Print("=== MakeArray ===");
					TArray<int> Result;
					Result.Add(10);
					Result.Add(20);
					Result.Add(30);
					Print("Created array with " + Result.Num() + " elements");
					return Result;
				}

				// Return TMap
				TMap<int, FString> MakeMap()
				{
					Print("=== MakeMap ===");
					TMap<int, FString> Result;
					Result.Add(1, "One");
					Result.Add(2, "Two");
					Print("Created map with " + Result.Num() + " entries");
					return Result;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("=== Container as Return Value Test ===");

					TArray<int> MyArray = MakeArray();
					ArraySize = MyArray.Num();
					Print("Received array size: " + ArraySize);

					TMap<int, FString> MyMap = MakeMap();
					MapSize = MyMap.Num();
					Print("Received map size: " + MapSize);
				}
			}
			)AS");
        FContainerAdvancedFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("ContainerAsReturnValue.as"),TEXT("ACoverageContainerReturnActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); if(!Started) return;
        CheckInt(Fixture.Actor,TEXT("ArraySize"),3);
        CheckInt(Fixture.Actor,TEXT("MapSize"),2);
    }
    // Original full script and observations: AngelscriptCoverageContainerAdvancedTests.cpp::ContainerReferenceReturn.
    void ContainerReferenceReturn()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageContainerReferenceReturnActor : AActor
			{
				UPROPERTY()
				TArray<int> Values;

				UPROPERTY()
				int RefSize = 0;

				UPROPERTY()
				int FirstValue = 0;

				TArray<int>& GetValuesRef()
				{
					return Values;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Values.Add(10);
					Values.Add(20);

					TArray<int>& Ref = GetValuesRef();
					Ref.Add(30);

					RefSize = Values.Num();
					FirstValue = Ref[0];
				}
			}
			)AS");
        FContainerAdvancedFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("ContainerReferenceReturn.as"),TEXT("ACoverageContainerReferenceReturnActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); if(!Started) return;
        CheckInt(Fixture.Actor,TEXT("RefSize"),3);
        CheckInt(Fixture.Actor,TEXT("FirstValue"),10);
    }
    // Original full script and observations: AngelscriptCoverageContainerAdvancedTests.cpp::ArrayOfStructsContainingArrays.
    void ArrayOfStructsContainingArrays()
    {
        const FString Source=TEXT(R"AS(
			USTRUCT()
			struct FArrayPayload
			{
				UPROPERTY()
				TArray<int> Values;
			}

			UCLASS()
			class ACoverageContainerArrayStructArrayActor : AActor
			{
				UPROPERTY()
				TArray<FArrayPayload> Payloads;

				UPROPERTY()
				int PayloadCount = 0;

				UPROPERTY()
				int FirstInnerSize = 0;

				UPROPERTY()
				int SecondInnerFirstValue = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FArrayPayload First;
					First.Values.Add(1);
					First.Values.Add(2);

					FArrayPayload Second;
					Second.Values.Add(10);
					Second.Values.Add(20);
					Second.Values.Add(30);

					Payloads.Add(First);
					Payloads.Add(Second);

					PayloadCount = Payloads.Num();
					FirstInnerSize = Payloads[0].Values.Num();
					SecondInnerFirstValue = Payloads[1].Values[0];
				}
			}
			)AS");
        FContainerAdvancedFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("ArrayOfStructsContainingArrays.as"),TEXT("ACoverageContainerArrayStructArrayActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); if(!Started) return;
        CheckInt(Fixture.Actor,TEXT("PayloadCount"),2);
        CheckInt(Fixture.Actor,TEXT("FirstInnerSize"),2);
        CheckInt(Fixture.Actor,TEXT("SecondInnerFirstValue"),10);
    }
    // Original full script and observations: AngelscriptCoverageContainerAdvancedTests.cpp::NestedContainerCombinationsUnsupported.
    void NestedContainerCombinationsUnsupported()
    {
        TestRunner->AddExpectedError(TEXT("Angelscript: An error was encountered during angelscript hot reload. Keeping old angelscript code active."),EAutomationExpectedErrorFlags::Contains,1);
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageContainerArrayOfMapsActor : AActor
			{
				UPROPERTY()
				TArray<TMap<int, FString>> ArrayOfMaps;
			}
			)AS");
        FContainerAdvancedFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("NestedContainerCombinationsUnsupported.as"),TEXT("ACoverageContainerArrayOfMapsActor"));
        ASSERT_THAT(IsFalse(Started));
        ASSERT_THAT(IsTrue(Fixture.Runtime.GetState()==EAngelscriptRuntimeState::Failed,*Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("Containers cannot be nested in other containers")),*Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("NestedContainerCombinationsUnsupported.as")),*Fixture.Error));
        ASSERT_THAT(AreEqual(0,Fixture.Runtime.GetPublishedModuleCount()));
        ASSERT_THAT(IsNull(Fixture.Runtime.FindScriptClass(TEXT("ACoverageContainerArrayOfMapsActor"))));
        ASSERT_THAT(IsNull(Fixture.Runtime.GetScriptEngine()));
    }
    // Original full script and observations: AngelscriptCoverageContainerAdvancedTests.cpp::ContainerIteratorAdvancedOperations.
    void ContainerIteratorAdvancedOperations()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageContainerIteratorAdvancedActor : AActor
			{
				UPROPERTY()
				int ArrayCopyAssignSum = 0;

				UPROPERTY()
				int ArrayMutableWriteSum = 0;

				UPROPERTY()
				int MapCopyAssignKeySum = 0;

				UPROPERTY()
				int MapCopyAssignValueSum = 0;

				UPROPERTY()
				int MapMutationVisitedCount = 0;

				UPROPERTY()
				int MapMutationRemainingCount = 0;

				UPROPERTY()
				int MapMutationUpdatedValueSum = 0;

				UPROPERTY()
				int MapMutationRemovedKeyCount = 0;

				UPROPERTY()
				int SetCopyAssignSum = 0;

				UPROPERTY()
				int SetCopyAssignVisitCount = 0;

				void ExerciseArrayIterator()
				{
					TArray<int> Values;
					Values.Add(1);
					Values.Add(2);
					Values.Add(3);
					Values.Add(4);

					TArrayIterator<int> Original = Values.Iterator();
					TArrayIterator<int> Copied = Original;
					TArrayIterator<int> Assigned = Values.Iterator();
					Assigned = Copied;

					while (Original.CanProceed)
					{
						ArrayCopyAssignSum += Original.Proceed();
					}

					while (Copied.CanProceed)
					{
						ArrayCopyAssignSum += Copied.Proceed();
					}

					while (Assigned.CanProceed)
					{
						ArrayCopyAssignSum += Assigned.Proceed();
					}

					TArrayIterator<int> Mutating = Values.Iterator();
					if (Mutating.CanProceed)
					{
						Mutating.Proceed() = 10;
					}

					ArrayMutableWriteSum = Values[0] + Values[1] + Values[2] + Values[3];
				}

				void ExerciseMapIterator()
				{
					TMap<int, int> Values;
					Values.Add(1, 10);
					Values.Add(2, 20);
					Values.Add(3, 30);

					TMapIterator<int, int> Original = Values.Iterator();
					TMapIterator<int, int> Copied = Original;
					TMapIterator<int, int> Assigned = Values.Iterator();
					Assigned = Copied;

					while (Original.CanProceed)
					{
						Original.Proceed();
						MapCopyAssignKeySum += Original.GetKey();
						MapCopyAssignValueSum += Original.GetValue();
					}

					while (Copied.CanProceed)
					{
						Copied.Proceed();
						MapCopyAssignKeySum += Copied.GetKey();
						MapCopyAssignValueSum += Copied.GetValue();
					}

					while (Assigned.CanProceed)
					{
						Assigned.Proceed();
						MapCopyAssignKeySum += Assigned.GetKey();
						MapCopyAssignValueSum += Assigned.GetValue();
					}

					TMap<int, int> MutableValues;
					MutableValues.Add(1, 10);
					MutableValues.Add(2, 20);
					MutableValues.Add(3, 30);
					MutableValues.Add(4, 40);

					TMapIterator<int, int> Mutating = MutableValues.Iterator();
					while (Mutating.CanProceed)
					{
						Mutating.Proceed();
						MapMutationVisitedCount++;

						if (Mutating.GetKey() == 2 || Mutating.GetKey() == 4)
						{
							Mutating.RemoveCurrent();
						}
						else
						{
							int NewValue = Mutating.GetValue() + 100;
							Mutating.SetValue(NewValue);
						}
					}

					MapMutationRemainingCount = MutableValues.Num();

					int FoundValue = 0;
					if (MutableValues.Find(1, FoundValue))
					{
						MapMutationUpdatedValueSum += FoundValue;
					}

					if (MutableValues.Find(3, FoundValue))
					{
						MapMutationUpdatedValueSum += FoundValue;
					}

					if (MutableValues.Contains(2))
					{
						MapMutationRemovedKeyCount++;
					}

					if (MutableValues.Contains(4))
					{
						MapMutationRemovedKeyCount++;
					}
				}

				void ExerciseSetIterator()
				{
					TSet<int> Values;
					Values.Add(2);
					Values.Add(4);
					Values.Add(8);

					TSetIterator<int> Original = Values.Iterator();
					TSetIterator<int> Copied = Original;
					TSetIterator<int> Assigned = Values.Iterator();
					Assigned = Copied;

					while (Original.CanProceed)
					{
						SetCopyAssignSum += Original.Proceed();
						SetCopyAssignVisitCount++;
					}

					while (Copied.CanProceed)
					{
						SetCopyAssignSum += Copied.Proceed();
						SetCopyAssignVisitCount++;
					}

					while (Assigned.CanProceed)
					{
						SetCopyAssignSum += Assigned.Proceed();
						SetCopyAssignVisitCount++;
					}
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					ExerciseArrayIterator();
					ExerciseMapIterator();
					ExerciseSetIterator();
				}
			}
			)AS");
        FContainerAdvancedFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("ContainerIteratorAdvancedOperations.as"),TEXT("ACoverageContainerIteratorAdvancedActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); if(!Started) return;
        CheckInt(Fixture.Actor,TEXT("ArrayCopyAssignSum"),30);
        CheckInt(Fixture.Actor,TEXT("ArrayMutableWriteSum"),19);
        CheckInt(Fixture.Actor,TEXT("MapCopyAssignKeySum"),18);
        CheckInt(Fixture.Actor,TEXT("MapCopyAssignValueSum"),180);
        CheckInt(Fixture.Actor,TEXT("MapMutationVisitedCount"),4);
        CheckInt(Fixture.Actor,TEXT("MapMutationRemainingCount"),2);
        CheckInt(Fixture.Actor,TEXT("MapMutationUpdatedValueSum"),240);
        CheckInt(Fixture.Actor,TEXT("MapMutationRemovedKeyCount"),0);
        CheckInt(Fixture.Actor,TEXT("SetCopyAssignSum"),42);
        CheckInt(Fixture.Actor,TEXT("SetCopyAssignVisitCount"),9);
    }
    // Original full script and observations: AngelscriptCoverageContainerAdvancedTests.cpp::NonUPropertyContainers.
    void NonUPropertyContainers()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageContainerNonUPropActor : AActor
			{
				UPROPERTY()
				int LocalArrayResult;

				UPROPERTY()
				int TempMapResult;

				void ProcessLocalArray()
				{
					Print("=== ProcessLocalArray ===");
					// Local container (not UPROPERTY)
					TArray<int> LocalArray;
					LocalArray.Add(100);
					LocalArray.Add(200);
					LocalArray.Add(300);
					Print("Local array size: " + LocalArray.Num());
					LocalArrayResult = LocalArray.Num();
				}

				void UseTempMap()
				{
					Print("=== UseTempMap ===");
					// Temporary container
					TMap<int, int> TempMap;
					TempMap.Add(1, 10);
					TempMap.Add(2, 20);
					TempMapResult = TempMap.Num();
					Print("Temp map size: " + TempMapResult);
					// Map goes out of scope here
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("=== Non-UPROPERTY Containers Test ===");
					ProcessLocalArray();
					UseTempMap();
				}
			}
			)AS");
        FContainerAdvancedFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("NonUPropertyContainers.as"),TEXT("ACoverageContainerNonUPropActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); if(!Started) return;
        CheckInt(Fixture.Actor,TEXT("LocalArrayResult"),3);
        CheckInt(Fixture.Actor,TEXT("TempMapResult"),2);
    }
};

TEST_CASE("AngelscriptBind.Game.ContainerAdvanced.ContainerAsParameter", "[Game][ContainerAdvanced]")
{
	FBindFixture_RuntimeContainerAdvancedTests_ContainerAdvanced_0 FixtureInstance;
	FixtureInstance.ContainerAsParameter();
}
TEST_CASE("AngelscriptBind.Game.ContainerAdvanced.ContainerAsReturnValue", "[Game][ContainerAdvanced]")
{
	FBindFixture_RuntimeContainerAdvancedTests_ContainerAdvanced_0 FixtureInstance;
	FixtureInstance.ContainerAsReturnValue();
}
TEST_CASE("AngelscriptBind.Game.ContainerAdvanced.ContainerReferenceReturn", "[Game][ContainerAdvanced]")
{
	FBindFixture_RuntimeContainerAdvancedTests_ContainerAdvanced_0 FixtureInstance;
	FixtureInstance.ContainerReferenceReturn();
}
TEST_CASE("AngelscriptBind.Game.ContainerAdvanced.ArrayOfStructsContainingArrays", "[Game][ContainerAdvanced]")
{
	FBindFixture_RuntimeContainerAdvancedTests_ContainerAdvanced_0 FixtureInstance;
	FixtureInstance.ArrayOfStructsContainingArrays();
}
TEST_CASE("AngelscriptBind.Game.ContainerAdvanced.NestedContainerCombinationsUnsupported", "[Game][ContainerAdvanced]")
{
	FBindFixture_RuntimeContainerAdvancedTests_ContainerAdvanced_0 FixtureInstance;
	FixtureInstance.NestedContainerCombinationsUnsupported();
}
TEST_CASE("AngelscriptBind.Game.ContainerAdvanced.ContainerIteratorAdvancedOperations", "[Game][ContainerAdvanced]")
{
	FBindFixture_RuntimeContainerAdvancedTests_ContainerAdvanced_0 FixtureInstance;
	FixtureInstance.ContainerIteratorAdvancedOperations();
}
TEST_CASE("AngelscriptBind.Game.ContainerAdvanced.NonUPropertyContainers", "[Game][ContainerAdvanced]")
{
	FBindFixture_RuntimeContainerAdvancedTests_ContainerAdvanced_0 FixtureInstance;
	FixtureInstance.NonUPropertyContainers();
}

#endif
