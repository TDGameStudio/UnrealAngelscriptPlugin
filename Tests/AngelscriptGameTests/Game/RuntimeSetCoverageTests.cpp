#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Core/AngelscriptEngine.h"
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
    struct FSetCoverageFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-set-coverage")/Id);
        FAngelscriptEngine Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write set coverage script"); return false; }
            FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASSetCoverage_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing map Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASSetCoverage_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing set coverage World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set set coverage GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FSetCoverageFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };
}
struct FBindFixture_RuntimeSetCoverageTests_SetCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using SetCoverage = FBindFixture_RuntimeSetCoverageTests_SetCoverage_0;

    void CheckInt(UObject* Actor,const TCHAR* Name,int32 Expected)
    { const auto* P=FindFProperty<FIntProperty>(Actor->GetClass(),Name); ASSERT_THAT(IsNotNull(P)); ASSERT_THAT(AreEqual(Expected,P->GetPropertyValue_InContainer(Actor),Name)); }
    void CheckBool(UObject* Actor,const TCHAR* Name,bool Expected)
    { const auto* P=FindFProperty<FBoolProperty>(Actor->GetClass(),Name); ASSERT_THAT(IsNotNull(P)); ASSERT_THAT(AreEqual(Expected,P->GetPropertyValue_InContainer(Actor),Name)); }
    void CheckSetCount(UObject* Actor,const TCHAR* Name,int32 Expected)
    { const auto* P=FindFProperty<FSetProperty>(Actor->GetClass(),Name); ASSERT_THAT(IsNotNull(P)); FScriptSetHelper Set(P,P->ContainerPtrToValuePtr<void>(Actor)); ASSERT_THAT(AreEqual(Expected,Set.Num(),Name)); }
    void CheckSetContainsInt(UObject* Actor,const TCHAR* Name,int32 Expected)
    {
        const auto* P=FindFProperty<FSetProperty>(Actor->GetClass(),Name); ASSERT_THAT(IsNotNull(P));
        const auto* Element=CastField<FIntProperty>(P->ElementProp); ASSERT_THAT(IsNotNull(Element));
        FScriptSetHelper Set(P,P->ContainerPtrToValuePtr<void>(Actor)); bool Found=false;
        for(int32 I=0;I<Set.GetMaxIndex();++I) if(Set.IsValidIndex(I)&&Element->GetPropertyValue(Set.GetElementPtr(I))==Expected) Found=true;
        ASSERT_THAT(IsTrue(Found,Name));
    }
    void CheckRejected(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName,std::initializer_list<const TCHAR*> ExpectedMethods)
    {
        FSetCoverageFixture Fixture; const bool Started=Fixture.Start(Source,Filename,ClassName);
        ASSERT_THAT(IsFalse(Started)); ASSERT_THAT(IsTrue(Fixture.Runtime.GetState()==EAngelscriptEngineState::Failed,*Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(Filename),*Fixture.Error));
        for(const TCHAR* Method:ExpectedMethods)
        {
            const FString Reason=FString(TEXT(":unresolved-member-call:"))+Method;
            const int32 At=Fixture.Error.Find(Reason,ESearchCase::CaseSensitive);
            ASSERT_THAT(IsTrue(At!=INDEX_NONE,*Fixture.Error));
            const int32 End=At+Reason.Len();
            ASSERT_THAT(IsTrue(End==Fixture.Error.Len()||FChar::IsWhitespace(Fixture.Error[End]),*Fixture.Error));
        }
        ASSERT_THAT(AreEqual(0,Fixture.Runtime.GetPublishedModuleCount()));
        ASSERT_THAT(IsNull(Fixture.Runtime.FindScriptClass(ClassName)));
        ASSERT_THAT(IsNull(Fixture.Runtime.GetScriptEngine()));
    }
    // Original full scripts and observations from AngelscriptCoverageTSetAdvancedTests.cpp::TSetAdvancedOperations.
    void TSetAdvancedOperations()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTSetAdvancedActor : AActor
			{
				UPROPERTY()
				TSet<int> TestSet;

				UPROPERTY()
				bool bContainsElement = false;

				UPROPERTY()
				bool bRemoved20 = false;

				UPROPERTY()
				bool bRemoved40 = false;

				UPROPERTY()
				int SizeBeforeEmpty = 0;

				UPROPERTY()
				int SizeAfterEmpty = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Setup test data
					TestSet.Add(10);
					TestSet.Add(20);
					TestSet.Add(30);
					TestSet.Add(40);
					TestSet.Add(50);

					// Test Contains()
					bContainsElement = TestSet.Contains(30);

					// Test Remove()
					bRemoved20 = TestSet.Remove(20);
					bRemoved40 = TestSet.Remove(40);

					// Test Empty()
					SizeBeforeEmpty = TestSet.Num();
					TestSet.Empty();
					SizeAfterEmpty = TestSet.Num();
				}
			}
			)AS");
        FSetCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("TSetAdvancedOperations.as"),TEXT("ACoverageTSetAdvancedActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckBool(Fixture.Actor,TEXT("bContainsElement"),true);
        CheckBool(Fixture.Actor,TEXT("bRemoved20"),true);
        CheckBool(Fixture.Actor,TEXT("bRemoved40"),true);
        CheckInt(Fixture.Actor,TEXT("SizeBeforeEmpty"),3);
        CheckInt(Fixture.Actor,TEXT("SizeAfterEmpty"),0);
        const FString Rejected=TEXT(R"AS(
			UCLASS()
			class ACoverageTSetFindUnsupportedActor : AActor
			{
				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TSet<int> Values;
					Values.Add(1);
					Values.Find(1);
				}
			}
			)AS");
        CheckRejected(Rejected,TEXT("TSetAdvancedOperationsUnsupported.as"),TEXT("ACoverageTSetFindUnsupportedActor"),{TEXT("Find")});
    }
    // Original full scripts and observations from AngelscriptCoverageTSetAdvancedTests.cpp::TSetIteration.
    void TSetIteration()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTSetIterationActor : AActor
			{
				UPROPERTY()
				TSet<int> TestSet;

				UPROPERTY()
				int Sum = 0;

				UPROPERTY()
				int IterationCount = 0;

				UPROPERTY()
				int MaxValue = 0;

				UPROPERTY()
				int ExplicitIteratorSum = 0;

				UPROPERTY()
				int ExplicitIteratorCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TestSet.Add(15);
					TestSet.Add(25);
					TestSet.Add(35);
					TestSet.Add(45);

					// Test for-each iteration
					for (int Value : TestSet)
					{
						Sum += Value;
						IterationCount++;
						if (Value > MaxValue)
						{
							MaxValue = Value;
						}
					}

					// Test explicit iterator API.
					TSetIterator<int> It = TestSet.Iterator();
					while (It.CanProceed)
					{
						ExplicitIteratorSum += It.Proceed();
						ExplicitIteratorCount++;
					}
				}
			}
			)AS");
        FSetCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("TSetIteration.as"),TEXT("ACoverageTSetIterationActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckInt(Fixture.Actor,TEXT("Sum"),120);
        CheckInt(Fixture.Actor,TEXT("IterationCount"),4);
        CheckInt(Fixture.Actor,TEXT("MaxValue"),45);
        CheckInt(Fixture.Actor,TEXT("ExplicitIteratorSum"),120);
        CheckInt(Fixture.Actor,TEXT("ExplicitIteratorCount"),4);
    }
    // Original full scripts and observations from AngelscriptCoverageTSetAdvancedTests.cpp::TSetSetOperations.
    void TSetSetOperations()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTSetSetOperationsActor : AActor
			{
				UPROPERTY()
				TSet<int> SetA;

				UPROPERTY()
				TSet<int> SetB;

				UPROPERTY()
				TSet<int> UnionResult;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Setup SetA: {1, 2, 3, 4, 5}
					SetA.Add(1);
					SetA.Add(2);
					SetA.Add(3);
					SetA.Add(4);
					SetA.Add(5);

					// Setup SetB: {3, 4, 5, 6, 7}
					SetB.Add(3);
					SetB.Add(4);
					SetB.Add(5);
					SetB.Add(6);
					SetB.Add(7);

					// Test Append(Set): A plus B = {1, 2, 3, 4, 5, 6, 7}
					UnionResult = SetA;
					UnionResult.Append(SetB);
				}
			}
			)AS");
        FSetCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("TSetSetOperations.as"),TEXT("ACoverageTSetSetOperationsActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckSetCount(Fixture.Actor,TEXT("UnionResult"),7);
        CheckSetContainsInt(Fixture.Actor,TEXT("UnionResult"),1);
        CheckSetContainsInt(Fixture.Actor,TEXT("UnionResult"),7);
        const FString Rejected=TEXT(R"AS(
			UCLASS()
			class ACoverageTSetSetOperationAliasesActor : AActor
			{
				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TSet<int> Values;
					TSet<int> Other;
					Values.Union(Other);
					Values.Intersect(Other);
					Values.Difference(Other);
					Values.Includes(Other);
					Values.FilterByPredicate(1);
				}
			}
			)AS");
        CheckRejected(Rejected,TEXT("TSetSetOperationsUnsupported.as"),TEXT("ACoverageTSetSetOperationAliasesActor"),{TEXT("Union"),TEXT("Intersect"),TEXT("Difference"),TEXT("Includes"),TEXT("FilterByPredicate")});
    }
    // Original full scripts and observations from AngelscriptCoverageTSetAdvancedTests.cpp::TSetElementTypes.
    void TSetElementTypes()
    {
        const FString Source=TEXT(R"AS(
			enum class ETestEnum
			{
				Alpha,
				Beta,
				Gamma,
				Delta
			}

			UCLASS()
			class ACoverageTSetElementTypesActor : AActor
			{
				UPROPERTY()
				TSet<FString> StringSet;

				UPROPERTY()
				TSet<FName> NameSet;

				UPROPERTY()
				TSet<ETestEnum> EnumSet;

				UPROPERTY()
				TSet<FVector> VectorSet;

				UPROPERTY()
				bool bStringContains = false;

				UPROPERTY()
				bool bNameContains = false;

				UPROPERTY()
				bool bEnumContains = false;

				UPROPERTY()
				bool bVectorContains = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// FString set
					StringSet.Add("Apple");
					StringSet.Add("Banana");
					StringSet.Add("Cherry");
					StringSet.Add("Date");
					bStringContains = StringSet.Contains("Banana");

					// FName set
					NameSet.Add(FName("Red"));
					NameSet.Add(FName("Green"));
					NameSet.Add(FName("Blue"));
					NameSet.Add(FName("Yellow"));
					bNameContains = NameSet.Contains(FName("Green"));

					// Enum set
					EnumSet.Add(ETestEnum::Alpha);
					EnumSet.Add(ETestEnum::Beta);
					EnumSet.Add(ETestEnum::Gamma);
					bEnumContains = EnumSet.Contains(ETestEnum::Beta);

					// FVector set
					VectorSet.Add(FVector(1.0, 0.0, 0.0));
					VectorSet.Add(FVector(0.0, 1.0, 0.0));
					VectorSet.Add(FVector(0.0, 0.0, 1.0));
					bVectorContains = VectorSet.Contains(FVector(0.0, 1.0, 0.0));
				}
			}
			)AS");
        FSetCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("TSetElementTypes.as"),TEXT("ACoverageTSetElementTypesActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckBool(Fixture.Actor,TEXT("bStringContains"),true);
        CheckBool(Fixture.Actor,TEXT("bNameContains"),true);
        CheckBool(Fixture.Actor,TEXT("bEnumContains"),true);
        CheckBool(Fixture.Actor,TEXT("bVectorContains"),true);
        CheckSetCount(Fixture.Actor,TEXT("StringSet"),4);
        CheckSetCount(Fixture.Actor,TEXT("NameSet"),4);
        CheckSetCount(Fixture.Actor,TEXT("EnumSet"),3);
        CheckSetCount(Fixture.Actor,TEXT("VectorSet"),3);
    }
    // Original full scripts and observations from AngelscriptCoverageTSetAdvancedTests.cpp::TSetAsParameter.
    void TSetAsParameter()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTSetParameterActor : AActor
			{
				UPROPERTY()
				TSet<int> OriginalSet;

				UPROPERTY()
				TSet<int> ModifiedSet;

				UPROPERTY()
				TSet<int> ReturnedSet;

				UPROPERTY()
				int SumFromConstRef = 0;

				// Function taking const ref (read-only)
				int SumSetElements(const TSet<int>& InSet)
				{
					int Sum = 0;
					for (int Value : InSet)
					{
						Sum += Value;
					}
					return Sum;
				}

				// Function taking mutable ref (can modify)
				void AddElementsToSet(TSet<int>& InSet, int Value1, int Value2)
				{
					InSet.Add(Value1);
					InSet.Add(Value2);
				}

				// Function returning TSet
				TSet<int> CreateEvenNumberSet(int MaxValue)
				{
					TSet<int> Result;
					for (int i = 0; i <= MaxValue; i += 2)
					{
						Result.Add(i);
					}
					return Result;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Setup original set
					OriginalSet.Add(1);
					OriginalSet.Add(2);
					OriginalSet.Add(3);

					// Test const ref parameter
					SumFromConstRef = SumSetElements(OriginalSet);

					// Test mutable ref parameter
					ModifiedSet = OriginalSet; // Copy
					AddElementsToSet(ModifiedSet, 4, 5);

					// Test return value
					ReturnedSet = CreateEvenNumberSet(10);
				}
			}
			)AS");
        FSetCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("TSetAsParameter.as"),TEXT("ACoverageTSetParameterActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckInt(Fixture.Actor,TEXT("SumFromConstRef"),6);
        CheckSetCount(Fixture.Actor,TEXT("OriginalSet"),3);
        CheckSetCount(Fixture.Actor,TEXT("ModifiedSet"),5);
        CheckSetCount(Fixture.Actor,TEXT("ReturnedSet"),6);
    }
    // Original full scripts and observations from AngelscriptCoverageTSetAdvancedTests.cpp::TSetArrayConversion.
    void TSetArrayConversion()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTSetArrayConversionActor : AActor
			{
				UPROPERTY()
				TSet<int> UniqueSet;

				UPROPERTY()
				TArray<int> SourceArray;

				UPROPERTY()
				int SetSize = 0;

				UPROPERTY()
				bool bSetContainsAll = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					SourceArray.Add(100);
					SourceArray.Add(200);
					SourceArray.Add(300);
					SourceArray.Add(400);
					SourceArray.Add(400);

					UniqueSet.Append(SourceArray);
					SetSize = UniqueSet.Num();

					// Verify all elements present (order may vary)
					bSetContainsAll =
						UniqueSet.Contains(100) &&
						UniqueSet.Contains(200) &&
						UniqueSet.Contains(300) &&
						UniqueSet.Contains(400);
				}
			}
			)AS");
        FSetCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("TSetArrayConversion.as"),TEXT("ACoverageTSetArrayConversionActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckInt(Fixture.Actor,TEXT("SetSize"),4);
        CheckBool(Fixture.Actor,TEXT("bSetContainsAll"),true);
        const FString Rejected=TEXT(R"AS(
			UCLASS()
			class ACoverageTSetArrayConversionUnsupportedActor : AActor
			{
				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TSet<int> Values;
					Values.Add(1);
					TArray<int> Converted = Values.Array();
				}
			}
			)AS");
        CheckRejected(Rejected,TEXT("TSetArrayConversionUnsupported.as"),TEXT("ACoverageTSetArrayConversionUnsupportedActor"),{TEXT("Array")});
    }
    // Original full scripts and observations from AngelscriptCoverageTSetAdvancedTests.cpp::TSetDuplicateDedupeRemoveReset.
    void TSetDuplicateDedupeRemoveReset()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTSetDuplicateDedupeRemoveResetActor : AActor
			{
				UPROPERTY()
				TSet<int> Values;

				UPROPERTY()
				int SizeAfterDuplicates = 0;

				UPROPERTY()
				bool bContainsBeforeRemove = false;

				UPROPERTY()
				bool bRemoveExistingReturned = false;

				UPROPERTY()
				bool bRemoveMissingReturned = true;

				UPROPERTY()
				bool bContainsAfterRemove = true;

				UPROPERTY()
				int SizeAfterRemove = 0;

				UPROPERTY()
				bool bResetClearedSet = false;

				UPROPERTY()
				bool bAddAfterResetWorked = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Values.Add(7);
					Values.Add(7);
					Values.Add(11);
					Values.Add(11);

					SizeAfterDuplicates = Values.Num();
					bContainsBeforeRemove = Values.Contains(7) && Values.Contains(11);

					bRemoveExistingReturned = Values.Remove(7);
					bRemoveMissingReturned = Values.Remove(99);
					bContainsAfterRemove = Values.Contains(7);
					SizeAfterRemove = Values.Num();

					Values.Reset();
					bResetClearedSet = Values.Num() == 0 && !Values.Contains(11);

					Values.Add(13);
					bAddAfterResetWorked = Values.Num() == 1 && Values.Contains(13);
				}
			}
			)AS");
        FSetCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("TSetDuplicateDedupeRemoveReset.as"),TEXT("ACoverageTSetDuplicateDedupeRemoveResetActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckInt(Fixture.Actor,TEXT("SizeAfterDuplicates"),2);
        CheckBool(Fixture.Actor,TEXT("bContainsBeforeRemove"),true);
        CheckBool(Fixture.Actor,TEXT("bRemoveExistingReturned"),true);
        CheckBool(Fixture.Actor,TEXT("bRemoveMissingReturned"),false);
        CheckBool(Fixture.Actor,TEXT("bContainsAfterRemove"),false);
        CheckInt(Fixture.Actor,TEXT("SizeAfterRemove"),1);
        CheckBool(Fixture.Actor,TEXT("bResetClearedSet"),true);
        CheckBool(Fixture.Actor,TEXT("bAddAfterResetWorked"),true);
    }
    // Original full scripts and observations from AngelscriptCoverageTSetAdvancedTests.cpp::TSetResetAndCapacity.
    void TSetResetAndCapacity()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTSetResetCapacityActor : AActor
			{
				UPROPERTY()
				TSet<int> TestSet;

				UPROPERTY()
				int SizeBeforeReset = 0;

				UPROPERTY()
				int SizeAfterReset = 0;

				UPROPERTY()
				bool bReAddSuccess = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Add elements
					TestSet.Add(10);
					TestSet.Add(20);
					TestSet.Add(30);
					TestSet.Add(40);
					TestSet.Add(50);

					SizeBeforeReset = TestSet.Num();

					// Test Reset (clears but may preserve capacity)
					TestSet.Reset();
					SizeAfterReset = TestSet.Num();

					// Verify we can re-add elements after reset
					TestSet.Add(100);
					TestSet.Add(200);
					bReAddSuccess = (TestSet.Num() == 2) && TestSet.Contains(100) && TestSet.Contains(200);
				}
			}
			)AS");
        FSetCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("TSetResetAndCapacity.as"),TEXT("ACoverageTSetResetCapacityActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckInt(Fixture.Actor,TEXT("SizeBeforeReset"),5);
        CheckInt(Fixture.Actor,TEXT("SizeAfterReset"),0);
        CheckBool(Fixture.Actor,TEXT("bReAddSuccess"),true);
    }
};

TEST_CASE("AngelscriptBind.Game.SetCoverage.TSetAdvancedOperations", "[Game][SetCoverage]")
{
	FBindFixture_RuntimeSetCoverageTests_SetCoverage_0 FixtureInstance;
	FixtureInstance.TSetAdvancedOperations();
}
TEST_CASE("AngelscriptBind.Game.SetCoverage.TSetIteration", "[Game][SetCoverage]")
{
	FBindFixture_RuntimeSetCoverageTests_SetCoverage_0 FixtureInstance;
	FixtureInstance.TSetIteration();
}
TEST_CASE("AngelscriptBind.Game.SetCoverage.TSetSetOperations", "[Game][SetCoverage]")
{
	FBindFixture_RuntimeSetCoverageTests_SetCoverage_0 FixtureInstance;
	FixtureInstance.TSetSetOperations();
}
TEST_CASE("AngelscriptBind.Game.SetCoverage.TSetElementTypes", "[Game][SetCoverage]")
{
	FBindFixture_RuntimeSetCoverageTests_SetCoverage_0 FixtureInstance;
	FixtureInstance.TSetElementTypes();
}
TEST_CASE("AngelscriptBind.Game.SetCoverage.TSetAsParameter", "[Game][SetCoverage]")
{
	FBindFixture_RuntimeSetCoverageTests_SetCoverage_0 FixtureInstance;
	FixtureInstance.TSetAsParameter();
}
TEST_CASE("AngelscriptBind.Game.SetCoverage.TSetArrayConversion", "[Game][SetCoverage]")
{
	FBindFixture_RuntimeSetCoverageTests_SetCoverage_0 FixtureInstance;
	FixtureInstance.TSetArrayConversion();
}
TEST_CASE("AngelscriptBind.Game.SetCoverage.TSetDuplicateDedupeRemoveReset", "[Game][SetCoverage]")
{
	FBindFixture_RuntimeSetCoverageTests_SetCoverage_0 FixtureInstance;
	FixtureInstance.TSetDuplicateDedupeRemoveReset();
}
TEST_CASE("AngelscriptBind.Game.SetCoverage.TSetResetAndCapacity", "[Game][SetCoverage]")
{
	FBindFixture_RuntimeSetCoverageTests_SetCoverage_0 FixtureInstance;
	FixtureInstance.TSetResetAndCapacity();
}

#endif
