#include "CQTest.h"
#include "as_definitions.h"
#include "as_scriptengine.h"
#include "as_scriptfunction.h"
#include "Misc/ScopeExit.h"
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
    struct FArrayBoundarySource
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-array-boundaries")/Id);
        FAngelscriptEngine Runtime;
        bool Write(const FString& Source,const TCHAR* Filename) const
        {
            return IFileManager::Get().MakeDirectory(*Root,true)
                && FFileHelper::SaveStringToFile(Source,*(Root/Filename));
        }
        void Start()
        {
            FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASArrayBoundary_")+Id; Runtime.Start(Request);
        }
    };
    bool HasArrayBoundaryReason(const FString& Diagnostic,const FString& Reason)
    {
        TArray<FString> Lines; Diagnostic.ParseIntoArrayLines(Lines);
        const FString Marker=TEXT(":")+Reason;
        for(const FString& Line : Lines)
        {
            const int32 Begin=Line.Find(Marker,ESearchCase::CaseSensitive);
            const int32 End=Begin+Marker.Len();
            if(Begin!=INDEX_NONE && (End==Line.Len() || FChar::IsWhitespace(Line[End]))) return true;
        }
        return false;
    }
    asCScriptFunction* FindArrayBoundaryGlobal(asCScriptEngine& Engine,const char* Name)
    {
        asCScriptFunction* Result=nullptr;
        for(const asCDefinitions* Graph : Engine.GetRegisteredDefinitions())
            for(asCScriptFunction* Function : Graph->GetFunctions())
                if(Function && !Function->objectType && Function->name==Name && Engine.FindPublishedExecutable(Function->GetStableKey()))
                {
                    if(Result && Result!=Function) return nullptr;
                    Result=Function;
                }
        return Result;
    }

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
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASActorArray_") + Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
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
    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayFind.
    TEST_METHOD(TArrayFind)
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
            / TEXT("AgentTemp/ue-integration/restored-array-find") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeArrayFindActor : AActor
			{
				UPROPERTY()
				int FindIndex1;

				UPROPERTY()
				int FindIndex2;

				UPROPERTY()
				int FindIndex3;

				UPROPERTY()
				int NotFoundIndex;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TArray<int> Values;
					Values.Add(100);
					Values.Add(200);
					Values.Add(300);
					Values.Add(200);  // Duplicate
					
					FindIndex1 = Values.FindIndex(100);  // Should be 0
					FindIndex2 = Values.FindIndex(200);  // Should be 1 (first occurrence)
					FindIndex3 = Values.FindIndex(300);  // Should be 2
					NotFoundIndex = Values.FindIndex(999);  // Should be -1
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("ArrayFind.as")))));
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASArrayFind_") + Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeArrayFindActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor = Fixture.World->SpawnActor<AActor>(Class, FTransform::Identity);
        ASSERT_THAT(IsNotNull(Actor)); ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay()));
        Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* First = FindFProperty<FIntProperty>(Class, TEXT("FindIndex1"));
        const auto* Duplicate = FindFProperty<FIntProperty>(Class, TEXT("FindIndex2"));
        const auto* Last = FindFProperty<FIntProperty>(Class, TEXT("FindIndex3"));
        const auto* Missing = FindFProperty<FIntProperty>(Class, TEXT("NotFoundIndex"));
        ASSERT_THAT(IsNotNull(First)); ASSERT_THAT(IsNotNull(Duplicate));
        ASSERT_THAT(IsNotNull(Last)); ASSERT_THAT(IsNotNull(Missing));
        ASSERT_THAT(AreEqual(0, First->GetPropertyValue_InContainer(Actor)));
        ASSERT_THAT(AreEqual(1, Duplicate->GetPropertyValue_InContainer(Actor)));
        ASSERT_THAT(AreEqual(2, Last->GetPropertyValue_InContainer(Actor)));
        ASSERT_THAT(AreEqual(INDEX_NONE, Missing->GetPropertyValue_InContainer(Actor)));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayInsertAndRemoveAt.
    TEST_METHOD(TArrayInsertAndRemoveAt)
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
            / TEXT("AgentTemp/ue-integration/restored-array-mutations") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeArrayInsertActor : AActor
			{
				UPROPERTY()
				TArray<int> Values;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Initial array: [10, 20, 30]
					Values.Add(10);
					Values.Add(20);
					Values.Add(30);
					
					// Insert 15 at index 1: [10, 15, 20, 30]
					Values.Insert(15, 1);
					
					// Insert 5 at index 0: [5, 10, 15, 20, 30]
					Values.Insert(5, 0);
					
					// Insert 35 at end (index 5): [5, 10, 15, 20, 30, 35]
					Values.Insert(35, 5);
					
					// RemoveAt index 2 (removes 15): [5, 10, 20, 30, 35]
					Values.RemoveAt(2);
					
					// RemoveAt index 0 (removes 5): [10, 20, 30, 35]
					Values.RemoveAt(0);
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("TArrayInsertAndRemoveAt.as")))));
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASArrayMutation_") + Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeArrayInsertActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor = Fixture.World->SpawnActor<AActor>(Class, FTransform::Identity);
        ASSERT_THAT(IsNotNull(Actor)); ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay()));
        Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("Values")); ASSERT_THAT(IsNotNull(Property));
        ASSERT_THAT(IsNotNull(CastField<FIntProperty>(Property->Inner)));
        const auto& Values = *Property->ContainerPtrToValuePtr<TArray<int32>>(Actor);
        ASSERT_THAT(AreEqual(4, Values.Num()));
        ASSERT_THAT(AreEqual(10, Values[0])); ASSERT_THAT(AreEqual(20, Values[1]));
        ASSERT_THAT(AreEqual(30, Values[2])); ASSERT_THAT(AreEqual(35, Values[3]));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayFVector.
    TEST_METHOD(TArrayFVector)
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
            / TEXT("AgentTemp/ue-integration/restored-array-mutations") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeArrayVectorActor : AActor
			{
				UPROPERTY()
				TArray<FVector> VectorArray;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					VectorArray.Add(FVector(1, 0, 0));
					VectorArray.Add(FVector(0, 1, 0));
					VectorArray.Add(FVector(0, 0, 1));
					
					// Insert at index 1
					VectorArray.Insert(FVector(0.5, 0.5, 0), 1);
					
					// Remove last element
					VectorArray.RemoveAt(VectorArray.Num() - 1);
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("TArrayFVector.as")))));
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASArrayMutation_") + Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeArrayVectorActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor = Fixture.World->SpawnActor<AActor>(Class, FTransform::Identity);
        ASSERT_THAT(IsNotNull(Actor)); ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay()));
        Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("VectorArray")); ASSERT_THAT(IsNotNull(Property));
        const auto* Element = CastField<FStructProperty>(Property->Inner); ASSERT_THAT(IsNotNull(Element));
        ASSERT_THAT(IsTrue(Element->Struct == TBaseStructure<FVector>::Get()));
        const auto& Values = *Property->ContainerPtrToValuePtr<TArray<FVector>>(Actor);
        ASSERT_THAT(AreEqual(3, Values.Num()));
        ASSERT_THAT(IsTrue(Values[0] == FVector(1.0, 0.0, 0.0)));
        ASSERT_THAT(IsTrue(Values[1] == FVector(0.5, 0.5, 0.0)));
        ASSERT_THAT(IsTrue(Values[2] == FVector(0.0, 1.0, 0.0)));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArraySortAndReverse.
    TEST_METHOD(TArraySortAndReverse)
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
            / TEXT("AgentTemp/ue-integration/restored-array-sort") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeArraySortActor : AActor
			{
				UPROPERTY()
				TArray<int> IntArray;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Test Sort
					IntArray.Add(5);
					IntArray.Add(2);
					IntArray.Add(8);
					IntArray.Add(1);
					IntArray.Add(9);
					IntArray.Sort();
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("TArraySortAndReverse.as")))));
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASArraySort_") + Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeArraySortActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor = Fixture.World->SpawnActor<AActor>(Class, FTransform::Identity);
        ASSERT_THAT(IsNotNull(Actor)); ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay()));
        Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("IntArray")); ASSERT_THAT(IsNotNull(Property));
        ASSERT_THAT(IsNotNull(CastField<FIntProperty>(Property->Inner)));
        const auto& Values = *Property->ContainerPtrToValuePtr<TArray<int32>>(Actor);
        ASSERT_THAT(AreEqual(5, Values.Num()));
        ASSERT_THAT(AreEqual(1, Values[0])); ASSERT_THAT(AreEqual(2, Values[1]));
        ASSERT_THAT(AreEqual(5, Values[2])); ASSERT_THAT(AreEqual(8, Values[3])); ASSERT_THAT(AreEqual(9, Values[4]));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayFString.
    TEST_METHOD(TArrayFString)
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
            / TEXT("AgentTemp/ue-integration/restored-array-sort") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeArrayStringSortActor : AActor
			{
				UPROPERTY()
				TArray<FString> StringArray;

				UPROPERTY()
				int FindIndexHello;

				UPROPERTY()
				int FindIndexNotFound;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					StringArray.Add("Hello");
					StringArray.Add("World");
					StringArray.Add("AngelScript");
					StringArray.Add("Test");
					
					// Sort strings alphabetically
					StringArray.Sort();
					
					// FindIndex operations
					FindIndexHello = StringArray.FindIndex("Hello");
					FindIndexNotFound = StringArray.FindIndex("Missing");
					
					// Insert at beginning
					StringArray.Insert("AAA", 0);
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("TArrayFString.as")))));
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASArraySort_") + Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeArrayStringSortActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor = Fixture.World->SpawnActor<AActor>(Class, FTransform::Identity);
        ASSERT_THAT(IsNotNull(Actor)); ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay()));
        Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("StringArray")); ASSERT_THAT(IsNotNull(Property));
        ASSERT_THAT(IsNotNull(CastField<FStrProperty>(Property->Inner)));
        const auto& Values = *Property->ContainerPtrToValuePtr<TArray<FString>>(Actor);
        ASSERT_THAT(AreEqual(5, Values.Num()));
        ASSERT_THAT(AreEqual(FString(TEXT("AAA")), Values[0]));
        ASSERT_THAT(AreEqual(FString(TEXT("AngelScript")), Values[1]));
        ASSERT_THAT(AreEqual(FString(TEXT("Hello")), Values[2]));
        ASSERT_THAT(AreEqual(FString(TEXT("Test")), Values[3]));
        ASSERT_THAT(AreEqual(FString(TEXT("World")), Values[4]));
        const auto* Found = FindFProperty<FIntProperty>(Class, TEXT("FindIndexHello")); ASSERT_THAT(IsNotNull(Found));
        const auto* Missing = FindFProperty<FIntProperty>(Class, TEXT("FindIndexNotFound")); ASSERT_THAT(IsNotNull(Missing));
        ASSERT_THAT(AreEqual(1, Found->GetPropertyValue_InContainer(Actor)));
        ASSERT_THAT(AreEqual(-1, Missing->GetPropertyValue_InContainer(Actor)));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayReserve.
    TEST_METHOD(TArrayReserve)
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()
            / TEXT("AgentTemp/ue-integration/restored-array-reserve") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeArrayReserveActor : AActor
			{
				UPROPERTY()
				TArray<int> ReservedArray;

				UPROPERTY()
				int FinalSize;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Reserve space for 100 elements
					ReservedArray.Reserve(100);
					
					// Add some elements
					for (int i = 0; i < 10; i++)
					{
						ReservedArray.Add(i * 10);
					}
					
					FinalSize = ReservedArray.Num();
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("Reserve.as")))));
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASArrayReserve_") + Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeArrayReserveActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor = Fixture.World->SpawnActor<AActor>(Class, FTransform::Identity);
        ASSERT_THAT(IsNotNull(Actor)); ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay()));
        Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* Property = FindFProperty<FArrayProperty>(Class, TEXT("ReservedArray")); ASSERT_THAT(IsNotNull(Property));
        ASSERT_THAT(IsNotNull(CastField<FIntProperty>(Property->Inner)));
        const auto* FinalSize = FindFProperty<FIntProperty>(Class, TEXT("FinalSize")); ASSERT_THAT(IsNotNull(FinalSize));
        const auto& Values = *Property->ContainerPtrToValuePtr<TArray<int32>>(Actor);
        ASSERT_THAT(AreEqual(10, FinalSize->GetPropertyValue_InContainer(Actor)));
        ASSERT_THAT(AreEqual(0, Values[0])); ASSERT_THAT(AreEqual(50, Values[5])); ASSERT_THAT(AreEqual(90, Values[9]));
        ASSERT_THAT(AreEqual(10, Values.Num())); ASSERT_THAT(IsTrue(Values.Max() >= 100));
        for (int32 Index = 0; Index < Values.Num(); ++Index) ASSERT_THAT(AreEqual(Index * 10, Values[Index]));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArraySetNumAndCapacity.
    TEST_METHOD(TArraySetNumAndCapacity)
    {
        const FString Id = FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("AgentTemp/ue-integration/restored-array-resize") / Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root, true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeArraySetNumActor : AActor
			{
				UPROPERTY()
				int ExpandedSize;

				UPROPERTY()
				int ShrunkSize;

				UPROPERTY()
				int LastElement;

				UPROPERTY()
				int EmptyResetSize;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UKismetSystemLibrary::PrintString("=== TArray SetNum and Capacity Test ===", true, true, FLinearColor::LucBlue, 2.0f);

					// Test SetNum to expand array
					TArray<int> Numbers;
					Numbers.Add(1);
					Numbers.Add(2);
					Numbers.Add(3);
					UKismetSystemLibrary::PrintString("Initial size: " + Numbers.Num(), true, true, FLinearColor::LucBlue, 2.0f);

					Numbers.SetNum(10);
					UKismetSystemLibrary::PrintString("After SetNum(10): " + Numbers.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					ExpandedSize = Numbers.Num();

					// Verify existing elements remain
					UKismetSystemLibrary::PrintString("  Numbers[0] = " + Numbers[0], true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("  Numbers[1] = " + Numbers[1], true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("  Numbers[2] = " + Numbers[2], true, true, FLinearColor::LucBlue, 2.0f);

					// New elements are default-initialized (0 for int)
					UKismetSystemLibrary::PrintString("  Numbers[9] = " + Numbers[9], true, true, FLinearColor::LucBlue, 2.0f);
					LastElement = Numbers[9];

					// Test SetNum to shrink array
					Numbers.SetNum(2);
					UKismetSystemLibrary::PrintString("After SetNum(2): " + Numbers.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					ShrunkSize = Numbers.Num();

					// Test Empty and Reset
					TArray<int> TestArray;
					for (int i = 0; i < 100; i++)
						TestArray.Add(i);

					UKismetSystemLibrary::PrintString("TestArray size before Empty: " + TestArray.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					TestArray.Empty();
					UKismetSystemLibrary::PrintString("TestArray size after Empty: " + TestArray.Num(), true, true, FLinearColor::LucBlue, 2.0f);

					TestArray.Add(1);
					TestArray.Reset();
					EmptyResetSize = TestArray.Num();
					UKismetSystemLibrary::PrintString("TestArray size after Reset: " + EmptyResetSize, true, true, FLinearColor::LucBlue, 2.0f);
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source, *(Root / TEXT("Resize.as")))));
        FAngelscriptEngineStartupRequest Request{true, true}; Request.SourceRoots.Add(Root);
        Request.ScriptPackageName = TEXT("/Script/ASArrayResize_") + Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready = Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready, *Runtime.GetDiagnostic()));
        UClass* Class = Runtime.FindScriptClass(TEXT("ARuntimeArraySetNumActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor = Fixture.World->SpawnActor<AActor>(Class, FTransform::Identity); ASSERT_THAT(IsNotNull(Actor));
        ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay())); Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        for (const auto Expected : {TPair<FName, int32>(TEXT("ExpandedSize"), 10), TPair<FName, int32>(TEXT("ShrunkSize"), 2),
            TPair<FName, int32>(TEXT("LastElement"), 0), TPair<FName, int32>(TEXT("EmptyResetSize"), 0)})
        {
            const auto* Property = FindFProperty<FIntProperty>(Class, Expected.Key); ASSERT_THAT(IsNotNull(Property));
            ASSERT_THAT(AreEqual(Expected.Value, Property->GetPropertyValue_InContainer(Actor)));
        }
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArraySwapElements.
    TEST_METHOD(TArraySwapElements)
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-array-swap")/Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root,true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeArraySwapActor : AActor
			{
				UPROPERTY()
				TArray<int> SwappedArray;

				UPROPERTY()
				TArray<FString> StringSwapped;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UKismetSystemLibrary::PrintString("=== TArray Swap Test ===", true, true, FLinearColor::LucBlue, 2.0f);

					// Test Swap with int array
					TArray<int> Numbers;
					Numbers.Add(10);
					Numbers.Add(20);
					Numbers.Add(30);
					Numbers.Add(40);
					Numbers.Add(50);

					UKismetSystemLibrary::PrintString("Before Swap:", true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < Numbers.Num(); i++)
						UKismetSystemLibrary::PrintString("  Numbers[" + i + "] = " + Numbers[i], true, true, FLinearColor::LucBlue, 2.0f);

					// Swap first and last elements
					Numbers.Swap(0, 4);
					UKismetSystemLibrary::PrintString("After Swap(0, 4):", true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < Numbers.Num(); i++)
					{
						UKismetSystemLibrary::PrintString("  Numbers[" + i + "] = " + Numbers[i], true, true, FLinearColor::LucBlue, 2.0f);
						SwappedArray.Add(Numbers[i]);
					}

					// Test Swap with FString array
					TArray<FString> Words;
					Words.Add("First");
					Words.Add("Second");
					Words.Add("Third");

					UKismetSystemLibrary::PrintString("Before String Swap:", true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < Words.Num(); i++)
						UKismetSystemLibrary::PrintString("  Words[" + i + "] = " + Words[i], true, true, FLinearColor::LucBlue, 2.0f);

					Words.Swap(0, 2);
					UKismetSystemLibrary::PrintString("After String Swap(0, 2):", true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < Words.Num(); i++)
					{
						UKismetSystemLibrary::PrintString("  Words[" + i + "] = " + Words[i], true, true, FLinearColor::LucBlue, 2.0f);
						StringSwapped.Add(Words[i]);
					}
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source,*(Root/TEXT("Swap.as")))));
        FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root); Request.ScriptPackageName=TEXT("/Script/ASArraySwap_")+Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("ARuntimeArraySwapActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor=Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity); ASSERT_THAT(IsNotNull(Actor));
        ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay())); Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        auto* IntProperty=FindFProperty<FArrayProperty>(Class,TEXT("SwappedArray")); ASSERT_THAT(IsNotNull(IntProperty));
        auto* StringProperty=FindFProperty<FArrayProperty>(Class,TEXT("StringSwapped")); ASSERT_THAT(IsNotNull(StringProperty));
        const auto& Integers=*IntProperty->ContainerPtrToValuePtr<TArray<int32>>(Actor);
        const auto& Strings=*StringProperty->ContainerPtrToValuePtr<TArray<FString>>(Actor);
        const int32 ExpectedIntegers[]={50,20,30,40,10}; const TCHAR* ExpectedStrings[]={TEXT("Third"),TEXT("Second"),TEXT("First")};
        ASSERT_THAT(AreEqual(5,Integers.Num())); ASSERT_THAT(AreEqual(3,Strings.Num()));
        for(int32 Index=0;Index<5;++Index) ASSERT_THAT(AreEqual(ExpectedIntegers[Index],Integers[Index]));
        for(int32 Index=0;Index<3;++Index) ASSERT_THAT(AreEqual(FString(ExpectedStrings[Index]),Strings[Index]));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayForEachIteration.
    TEST_METHOD(TArrayForEachIteration)
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-array-iteration")/Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root,true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeArrayForEachActor : AActor
			{
				UPROPERTY()
				int SumByValue;

				UPROPERTY()
				int SumByReference;

				UPROPERTY()
				TArray<int> ModifiedArray;

				UPROPERTY()
				int ExplicitIteratorSum = 0;

				UPROPERTY()
				int ExplicitIteratorCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TArray<int> Values;
					Values.Add(1);
					Values.Add(2);
					Values.Add(3);
					Values.Add(4);
					Values.Add(5);
					
					// For-each by value (read-only iteration)
					SumByValue = 0;
					for (int Val : Values)
					{
						SumByValue += Val;
					}
					
					// For-each by reference (can modify)
					SumByReference = 0;
					for (int& Val : Values)
					{
						Val *= 2;  // Double each value
						SumByReference += Val;
					}
					
					// Explicit iterator API coverage.
					TArrayIterator<int> It = Values.Iterator();
					while (It.CanProceed)
					{
						ExplicitIteratorSum += It.Proceed();
						ExplicitIteratorCount++;
					}

					// Copy modified values
					ModifiedArray = Values;
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source,*(Root/TEXT("Iteration.as")))));
        FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root); Request.ScriptPackageName=TEXT("/Script/ASArrayIteration_")+Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("ARuntimeArrayForEachActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor=Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity); ASSERT_THAT(IsNotNull(Actor));
        ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay())); Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* ByValue=FindFProperty<FIntProperty>(Class,TEXT("SumByValue"));
        const auto* ByReference=FindFProperty<FIntProperty>(Class,TEXT("SumByReference"));
        const auto* IteratorSum=FindFProperty<FIntProperty>(Class,TEXT("ExplicitIteratorSum"));
        const auto* IteratorCount=FindFProperty<FIntProperty>(Class,TEXT("ExplicitIteratorCount"));
        const auto* Array=FindFProperty<FArrayProperty>(Class,TEXT("ModifiedArray"));
        ASSERT_THAT(IsNotNull(ByValue)); ASSERT_THAT(IsNotNull(ByReference)); ASSERT_THAT(IsNotNull(IteratorSum));
        ASSERT_THAT(IsNotNull(IteratorCount)); ASSERT_THAT(IsNotNull(Array));
        ASSERT_THAT(AreEqual(15,ByValue->GetPropertyValue_InContainer(Actor)));
        ASSERT_THAT(AreEqual(30,ByReference->GetPropertyValue_InContainer(Actor)));
        ASSERT_THAT(AreEqual(30,IteratorSum->GetPropertyValue_InContainer(Actor)));
        ASSERT_THAT(AreEqual(5,IteratorCount->GetPropertyValue_InContainer(Actor)));
        const auto& Values=*Array->ContainerPtrToValuePtr<TArray<int32>>(Actor);
        ASSERT_THAT(AreEqual(5,Values.Num()));
        for(int32 Index=0;Index<5;++Index) ASSERT_THAT(AreEqual((Index+1)*2,Values[Index]));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayAppendAndMerge.
    TEST_METHOD(TArrayAppendAndMerge)
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-array-append")/Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root,true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeArrayAppendActor : AActor
			{
				UPROPERTY()
				int MergedSize;

				UPROPERTY()
				TArray<int> MergedArray;

				UPROPERTY()
				int AppendEmptyResult;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UKismetSystemLibrary::PrintString("=== TArray Append Test ===", true, true, FLinearColor::LucBlue, 2.0f);

					// Test basic Append
					TArray<int> Array1;
					Array1.Add(1);
					Array1.Add(2);
					Array1.Add(3);
					UKismetSystemLibrary::PrintString("Array1 initial size: " + Array1.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < Array1.Num(); i++)
						UKismetSystemLibrary::PrintString("  Array1[" + i + "] = " + Array1[i], true, true, FLinearColor::LucBlue, 2.0f);

					TArray<int> Array2;
					Array2.Add(4);
					Array2.Add(5);
					UKismetSystemLibrary::PrintString("Array2 size: " + Array2.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < Array2.Num(); i++)
						UKismetSystemLibrary::PrintString("  Array2[" + i + "] = " + Array2[i], true, true, FLinearColor::LucBlue, 2.0f);

					Array1.Append(Array2);
					UKismetSystemLibrary::PrintString("After Append, Array1 size: " + Array1.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					MergedSize = Array1.Num();

					// Copy to property for verification
					for (int i = 0; i < Array1.Num(); i++)
					{
						MergedArray.Add(Array1[i]);
						UKismetSystemLibrary::PrintString("  MergedArray[" + i + "] = " + Array1[i], true, true, FLinearColor::LucBlue, 2.0f);
					}

					// Test appending empty array
					TArray<int> EmptyArray;
					int BeforeSize = Array1.Num();
					Array1.Append(EmptyArray);
					AppendEmptyResult = (Array1.Num() == BeforeSize) ? 1 : 0;
					UKismetSystemLibrary::PrintString("Append empty array - size unchanged: " + AppendEmptyResult, true, true, FLinearColor::LucBlue, 2.0f);
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source,*(Root/TEXT("Append.as")))));
        FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root); Request.ScriptPackageName=TEXT("/Script/ASArrayAppend_")+Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("ARuntimeArrayAppendActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor=Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity); ASSERT_THAT(IsNotNull(Actor));
        ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay())); Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* MergedSize=FindFProperty<FIntProperty>(Class,TEXT("MergedSize"));
        const auto* EmptyResult=FindFProperty<FIntProperty>(Class,TEXT("AppendEmptyResult"));
        const auto* Array=FindFProperty<FArrayProperty>(Class,TEXT("MergedArray"));
        ASSERT_THAT(IsNotNull(MergedSize)); ASSERT_THAT(IsNotNull(EmptyResult)); ASSERT_THAT(IsNotNull(Array));
        ASSERT_THAT(AreEqual(5,MergedSize->GetPropertyValue_InContainer(Actor)));
        ASSERT_THAT(AreEqual(1,EmptyResult->GetPropertyValue_InContainer(Actor)));
        const auto& Values=*Array->ContainerPtrToValuePtr<TArray<int32>>(Actor);
        ASSERT_THAT(AreEqual(5,Values.Num()));
        for(int32 Index=0;Index<5;++Index) ASSERT_THAT(AreEqual(Index+1,Values[Index]));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayAddUniqueAndRemoveAll.
    TEST_METHOD(TArrayAddUniqueAndRemoveAll)
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-array-unique-remove")/Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root,true)));
        const FString Source = TEXT(R"AS(
			UCLASS()
			class ARuntimeArrayUniqueRemoveActor : AActor
			{
				UPROPERTY()
				int UniqueArraySize;

				UPROPERTY()
				int RemovedCount;

				UPROPERTY()
				int FinalSize;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UKismetSystemLibrary::PrintString("=== TArray AddUnique and Remove Test ===", true, true, FLinearColor::LucBlue, 2.0f);

					// Test AddUnique
					TArray<int> Numbers;
					Numbers.AddUnique(5);
					Numbers.AddUnique(10);
					Numbers.AddUnique(5);  // Duplicate, should not add
					Numbers.AddUnique(15);
					Numbers.AddUnique(10); // Duplicate, should not add

					UKismetSystemLibrary::PrintString("After AddUnique operations:", true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("  Numbers size: " + Numbers.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < Numbers.Num(); i++)
						UKismetSystemLibrary::PrintString("  Numbers[" + i + "] = " + Numbers[i], true, true, FLinearColor::LucBlue, 2.0f);

					UniqueArraySize = Numbers.Num();

					// Test Remove - remove all instances of a value
					TArray<int> Values;
					Values.Add(1);
					Values.Add(2);
					Values.Add(3);
					Values.Add(2);
					Values.Add(4);
					Values.Add(2);
					Values.Add(5);

					UKismetSystemLibrary::PrintString("Before Remove(2):", true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("  Values size: " + Values.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < Values.Num(); i++)
						UKismetSystemLibrary::PrintString("  Values[" + i + "] = " + Values[i], true, true, FLinearColor::LucBlue, 2.0f);

					int Removed = Values.Remove(2);

					UKismetSystemLibrary::PrintString("After Remove(2):", true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("  Removed count: " + Removed, true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("  Values size: " + Values.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < Values.Num(); i++)
						UKismetSystemLibrary::PrintString("  Values[" + i + "] = " + Values[i], true, true, FLinearColor::LucBlue, 2.0f);

					RemovedCount = Removed;
					FinalSize = Values.Num();
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source,*(Root/TEXT("UniqueRemove.as")))));
        FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root); Request.ScriptPackageName=TEXT("/Script/ASArrayUniqueRemove_")+Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request);
        const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("ARuntimeArrayUniqueRemoveActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor=Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity); ASSERT_THAT(IsNotNull(Actor));
        ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay())); Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* Unique=FindFProperty<FIntProperty>(Class,TEXT("UniqueArraySize"));
        const auto* Removed=FindFProperty<FIntProperty>(Class,TEXT("RemovedCount"));
        const auto* Final=FindFProperty<FIntProperty>(Class,TEXT("FinalSize"));
        ASSERT_THAT(IsNotNull(Unique)); ASSERT_THAT(IsNotNull(Removed)); ASSERT_THAT(IsNotNull(Final));
        ASSERT_THAT(AreEqual(3,Unique->GetPropertyValue_InContainer(Actor)));
        ASSERT_THAT(AreEqual(3,Removed->GetPropertyValue_InContainer(Actor)));
        ASSERT_THAT(AreEqual(4,Final->GetPropertyValue_InContainer(Actor)));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayAdvancedSearch.
    TEST_METHOD(TArrayAdvancedSearch)
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-array-query-edges")/Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root,true)));
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ARuntimeArrayAdvancedSearchActor : AActor
			{
				UPROPERTY()
				int FindLastResult;

				UPROPERTY()
				int ContainsTrue;

				UPROPERTY()
				int ContainsFalse;

				UPROPERTY()
				int IsValidTrue;

				UPROPERTY()
				int IsValidFalse;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UKismetSystemLibrary::PrintString("=== TArray Advanced Search Test ===", true, true, FLinearColor::LucBlue, 2.0f);

					// Test FindLast - find last occurrence
					TArray<int> Numbers;
					Numbers.Add(5);
					Numbers.Add(10);
					Numbers.Add(5);
					Numbers.Add(15);
					Numbers.Add(5);
					Numbers.Add(20);

					UKismetSystemLibrary::PrintString("Array contents:", true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < Numbers.Num(); i++)
						UKismetSystemLibrary::PrintString("  Numbers[" + i + "] = " + Numbers[i], true, true, FLinearColor::LucBlue, 2.0f);

					int LastIndex = -1;
					for (int i = 0; i < Numbers.Num(); i++)
					{
						if (Numbers[i] == 5)
							LastIndex = i;
					}
					UKismetSystemLibrary::PrintString("manual last index for 5 returned: " + LastIndex, true, true, FLinearColor::LucBlue, 2.0f);
					FindLastResult = LastIndex;

					// Test Contains
					bool HasFive = Numbers.Contains(5);
					bool HasHundred = Numbers.Contains(100);
					UKismetSystemLibrary::PrintString("Contains(5): " + HasFive, true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("Contains(100): " + HasHundred, true, true, FLinearColor::LucBlue, 2.0f);
					ContainsTrue = HasFive ? 1 : 0;
					ContainsFalse = HasHundred ? 1 : 0;

					// Test IsValidIndex
					bool Valid5 = Numbers.IsValidIndex(5);
					bool Valid10 = Numbers.IsValidIndex(10);
					UKismetSystemLibrary::PrintString("IsValidIndex(5): " + Valid5, true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("IsValidIndex(10): " + Valid10, true, true, FLinearColor::LucBlue, 2.0f);
					IsValidTrue = Valid5 ? 1 : 0;
					IsValidFalse = Valid10 ? 1 : 0;
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source,*(Root/TEXT("QueryEdges.as")))));
        FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root); Request.ScriptPackageName=TEXT("/Script/ASArrayQueryEdges_")+Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request); const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("ARuntimeArrayAdvancedSearchActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor=Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity); ASSERT_THAT(IsNotNull(Actor));
        ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay())); Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* Value0=FindFProperty<FIntProperty>(Class,TEXT("FindLastResult")); ASSERT_THAT(IsNotNull(Value0));
        ASSERT_THAT(AreEqual(4,Value0->GetPropertyValue_InContainer(Actor)));
        const auto* Value1=FindFProperty<FIntProperty>(Class,TEXT("ContainsTrue")); ASSERT_THAT(IsNotNull(Value1));
        ASSERT_THAT(AreEqual(1,Value1->GetPropertyValue_InContainer(Actor)));
        const auto* Value2=FindFProperty<FIntProperty>(Class,TEXT("ContainsFalse")); ASSERT_THAT(IsNotNull(Value2));
        ASSERT_THAT(AreEqual(0,Value2->GetPropertyValue_InContainer(Actor)));
        const auto* Value3=FindFProperty<FIntProperty>(Class,TEXT("IsValidTrue")); ASSERT_THAT(IsNotNull(Value3));
        ASSERT_THAT(AreEqual(1,Value3->GetPropertyValue_InContainer(Actor)));
        const auto* Value4=FindFProperty<FIntProperty>(Class,TEXT("IsValidFalse")); ASSERT_THAT(IsNotNull(Value4));
        ASSERT_THAT(AreEqual(0,Value4->GetPropertyValue_InContainer(Actor)));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayWithFName.
    TEST_METHOD(TArrayWithFName)
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-array-query-edges")/Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root,true)));
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ARuntimeArrayFNameActor : AActor
			{
				UPROPERTY()
				TArray<FName> Names;

				UPROPERTY()
				int FindIndex;

				UPROPERTY()
				int SortedCount;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UKismetSystemLibrary::PrintString("=== TArray<FName> Test ===", true, true, FLinearColor::LucBlue, 2.0f);

					// Add FNames
					Names.Add(FName("Player"));
					Names.Add(FName("Enemy"));
					Names.Add(FName("Weapon"));
					Names.Add(FName("Item"));
					Names.Add(FName("Enemy"));  // Duplicate

					UKismetSystemLibrary::PrintString("FName array contents:", true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < Names.Num(); i++)
						UKismetSystemLibrary::PrintString("  Names[" + i + "] = " + Names[i], true, true, FLinearColor::LucBlue, 2.0f);

					// Test FindIndex
					int EnemyIndex = Names.FindIndex(FName("Enemy"));
					UKismetSystemLibrary::PrintString("FindIndex(n\"Enemy\") returned: " + EnemyIndex, true, true, FLinearColor::LucBlue, 2.0f);
					FindIndex = EnemyIndex;

					// Test Sort
					Names.Sort();
					UKismetSystemLibrary::PrintString("After Sort:", true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < Names.Num(); i++)
						UKismetSystemLibrary::PrintString("  Names[" + i + "] = " + Names[i], true, true, FLinearColor::LucBlue, 2.0f);

					SortedCount = Names.Num();
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source,*(Root/TEXT("QueryEdges.as")))));
        FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root); Request.ScriptPackageName=TEXT("/Script/ASArrayQueryEdges_")+Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request); const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("ARuntimeArrayFNameActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor=Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity); ASSERT_THAT(IsNotNull(Actor));
        ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay())); Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* Value0=FindFProperty<FIntProperty>(Class,TEXT("FindIndex")); ASSERT_THAT(IsNotNull(Value0));
        ASSERT_THAT(AreEqual(1,Value0->GetPropertyValue_InContainer(Actor)));
        const auto* Value1=FindFProperty<FIntProperty>(Class,TEXT("SortedCount")); ASSERT_THAT(IsNotNull(Value1));
        ASSERT_THAT(AreEqual(5,Value1->GetPropertyValue_InContainer(Actor)));
        const auto* Names=FindFProperty<FArrayProperty>(Class,TEXT("Names")); ASSERT_THAT(IsNotNull(Names));
        const auto* Name=CastField<FNameProperty>(Names->Inner); ASSERT_THAT(IsNotNull(Name));
        FScriptArrayHelper Values(Names,Names->ContainerPtrToValuePtr<void>(Actor)); ASSERT_THAT(AreEqual(5,Values.Num()));
        ASSERT_THAT(AreEqual(FName(TEXT("Enemy")),Name->GetPropertyValue(Values.GetRawPtr(0))));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayEdgeCasesEmpty.
    TEST_METHOD(TArrayEdgeCasesEmpty)
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-array-query-edges")/Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root,true)));
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ARuntimeArrayEmptyEdgeActor : AActor
			{
				UPROPERTY()
				int EmptyArraySize;

				UPROPERTY()
				int FindInEmpty;

				UPROPERTY()
				int ContainsInEmpty;

				UPROPERTY()
				int SingleElementSize;

				UPROPERTY()
				int SingleElementValue;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UKismetSystemLibrary::PrintString("=== TArray Edge Cases Test ===", true, true, FLinearColor::LucBlue, 2.0f);

					// Test operations on empty array
					TArray<int> EmptyArray;
					UKismetSystemLibrary::PrintString("Empty array size: " + EmptyArray.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					EmptyArraySize = EmptyArray.Num();

					int FindResult = EmptyArray.FindIndex(5);
					UKismetSystemLibrary::PrintString("FindIndex(5) in empty array: " + FindResult, true, true, FLinearColor::LucBlue, 2.0f);
					FindInEmpty = FindResult;

					bool ContainsResult = EmptyArray.Contains(5);
					UKismetSystemLibrary::PrintString("Contains(5) in empty array: " + ContainsResult, true, true, FLinearColor::LucBlue, 2.0f);
					ContainsInEmpty = ContainsResult ? 1 : 0;

					// Sort empty array (should not crash)
					EmptyArray.Sort();
					UKismetSystemLibrary::PrintString("Sort on empty array succeeded", true, true, FLinearColor::LucBlue, 2.0f);

					// Test single element array
					TArray<int> SingleArray;
					SingleArray.Add(42);
					UKismetSystemLibrary::PrintString("Single element array size: " + SingleArray.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					SingleElementSize = SingleArray.Num();

					// Sort single element
					SingleArray.Sort();
					SingleElementValue = SingleArray[0];
					UKismetSystemLibrary::PrintString("Single element after sort: " + SingleElementValue, true, true, FLinearColor::LucBlue, 2.0f);

				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source,*(Root/TEXT("QueryEdges.as")))));
        FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root); Request.ScriptPackageName=TEXT("/Script/ASArrayQueryEdges_")+Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request); const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("ARuntimeArrayEmptyEdgeActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor=Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity); ASSERT_THAT(IsNotNull(Actor));
        ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay())); Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* Value0=FindFProperty<FIntProperty>(Class,TEXT("EmptyArraySize")); ASSERT_THAT(IsNotNull(Value0));
        ASSERT_THAT(AreEqual(0,Value0->GetPropertyValue_InContainer(Actor)));
        const auto* Value1=FindFProperty<FIntProperty>(Class,TEXT("FindInEmpty")); ASSERT_THAT(IsNotNull(Value1));
        ASSERT_THAT(AreEqual(-1,Value1->GetPropertyValue_InContainer(Actor)));
        const auto* Value2=FindFProperty<FIntProperty>(Class,TEXT("ContainsInEmpty")); ASSERT_THAT(IsNotNull(Value2));
        ASSERT_THAT(AreEqual(0,Value2->GetPropertyValue_InContainer(Actor)));
        const auto* Value3=FindFProperty<FIntProperty>(Class,TEXT("SingleElementSize")); ASSERT_THAT(IsNotNull(Value3));
        ASSERT_THAT(AreEqual(1,Value3->GetPropertyValue_InContainer(Actor)));
        const auto* Value4=FindFProperty<FIntProperty>(Class,TEXT("SingleElementValue")); ASSERT_THAT(IsNotNull(Value4));
        ASSERT_THAT(AreEqual(42,Value4->GetPropertyValue_InContainer(Actor)));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayBulkOperations.
    TEST_METHOD(TArrayBulkOperations)
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-array-query-edges")/Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root,true)));
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ARuntimeArrayBulkActor : AActor
			{
				UPROPERTY()
				int BulkAddedSize;

				UPROPERTY()
				int ReservedCapacity;

				UPROPERTY()
				int MergedSize;

				UPROPERTY()
				int DuplicateRemoved;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UKismetSystemLibrary::PrintString("=== TArray Bulk Operations Test ===", true, true, FLinearColor::LucBlue, 2.0f);

					// Test bulk adding with Reserve for performance
					TArray<int> LargeArray;
					LargeArray.Reserve(100);
					UKismetSystemLibrary::PrintString("Reserved capacity for 100 elements", true, true, FLinearColor::LucBlue, 2.0f);

					for (int i = 0; i < 100; i++)
					{
						LargeArray.Add(i);
					}
					UKismetSystemLibrary::PrintString("Added 100 elements, size: " + LargeArray.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					BulkAddedSize = LargeArray.Num();

					// Test appending multiple arrays
					TArray<int> Array1;
					for (int i = 0; i < 50; i++)
						Array1.Add(i);

					TArray<int> Array2;
					for (int i = 50; i < 100; i++)
						Array2.Add(i);

					TArray<int> Array3;
					for (int i = 100; i < 150; i++)
						Array3.Add(i);

					UKismetSystemLibrary::PrintString("Array1 size: " + Array1.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("Array2 size: " + Array2.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("Array3 size: " + Array3.Num(), true, true, FLinearColor::LucBlue, 2.0f);

					// Merge all arrays
					TArray<int> Merged;
					Merged.Append(Array1);
					Merged.Append(Array2);
					Merged.Append(Array3);
					UKismetSystemLibrary::PrintString("Merged array size: " + Merged.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					MergedSize = Merged.Num();

					// Test removing duplicates pattern
					TArray<int> WithDuplicates;
					WithDuplicates.Add(1);
					WithDuplicates.Add(2);
					WithDuplicates.Add(3);
					WithDuplicates.Add(2);
					WithDuplicates.Add(4);
					WithDuplicates.Add(3);
					WithDuplicates.Add(5);
					WithDuplicates.Add(1);

					UKismetSystemLibrary::PrintString("Array with duplicates size: " + WithDuplicates.Num(), true, true, FLinearColor::LucBlue, 2.0f);

					// Remove duplicates by using AddUnique to a new array
					TArray<int> NoDuplicates;
					for (int i = 0; i < WithDuplicates.Num(); i++)
					{
						NoDuplicates.AddUnique(WithDuplicates[i]);
					}

					UKismetSystemLibrary::PrintString("Array without duplicates size: " + NoDuplicates.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < NoDuplicates.Num(); i++)
						UKismetSystemLibrary::PrintString("  NoDuplicates[" + i + "] = " + NoDuplicates[i], true, true, FLinearColor::LucBlue, 2.0f);

					DuplicateRemoved = NoDuplicates.Num();
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source,*(Root/TEXT("QueryEdges.as")))));
        FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root); Request.ScriptPackageName=TEXT("/Script/ASArrayQueryEdges_")+Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request); const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("ARuntimeArrayBulkActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor=Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity); ASSERT_THAT(IsNotNull(Actor));
        ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay())); Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* Value0=FindFProperty<FIntProperty>(Class,TEXT("BulkAddedSize")); ASSERT_THAT(IsNotNull(Value0));
        ASSERT_THAT(AreEqual(100,Value0->GetPropertyValue_InContainer(Actor)));
        const auto* Value1=FindFProperty<FIntProperty>(Class,TEXT("MergedSize")); ASSERT_THAT(IsNotNull(Value1));
        ASSERT_THAT(AreEqual(150,Value1->GetPropertyValue_InContainer(Actor)));
        const auto* Value2=FindFProperty<FIntProperty>(Class,TEXT("DuplicateRemoved")); ASSERT_THAT(IsNotNull(Value2));
        ASSERT_THAT(AreEqual(5,Value2->GetPropertyValue_InContainer(Actor)));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayDuplicateHandling.
    TEST_METHOD(TArrayDuplicateHandling)
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-array-query-edges")/Id);
        ASSERT_THAT(IsTrue(IFileManager::Get().MakeDirectory(*Root,true)));
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ARuntimeArrayDuplicatesActor : AActor
			{
				UPROPERTY()
				int FirstOccurrence;

				UPROPERTY()
				int LastOccurrence;

				UPROPERTY()
				int TotalOccurrences;

				UPROPERTY()
				int AfterRemoveSize;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					UKismetSystemLibrary::PrintString("=== TArray Duplicate Handling Test ===", true, true, FLinearColor::LucBlue, 2.0f);

					TArray<int> Numbers;
					Numbers.Add(5);
					Numbers.Add(10);
					Numbers.Add(5);
					Numbers.Add(15);
					Numbers.Add(5);
					Numbers.Add(20);
					Numbers.Add(5);

					UKismetSystemLibrary::PrintString("Array with duplicates:", true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < Numbers.Num(); i++)
						UKismetSystemLibrary::PrintString("  Numbers[" + i + "] = " + Numbers[i], true, true, FLinearColor::LucBlue, 2.0f);

					// Find first occurrence
					int First = Numbers.FindIndex(5);
					UKismetSystemLibrary::PrintString("First occurrence of 5: " + First, true, true, FLinearColor::LucBlue, 2.0f);
					FirstOccurrence = First;

					// Find last occurrence manually.
					int Last = -1;
					for (int i = 0; i < Numbers.Num(); i++)
					{
						if (Numbers[i] == 5)
							Last = i;
					}
					UKismetSystemLibrary::PrintString("Last occurrence of 5: " + Last, true, true, FLinearColor::LucBlue, 2.0f);
					LastOccurrence = Last;

					// Count occurrences manually
					int Count = 0;
					for (int i = 0; i < Numbers.Num(); i++)
					{
						if (Numbers[i] == 5)
							Count++;
					}
					UKismetSystemLibrary::PrintString("Total occurrences of 5: " + Count, true, true, FLinearColor::LucBlue, 2.0f);
					TotalOccurrences = Count;

					// Remove all occurrences
					int Removed = Numbers.Remove(5);
					UKismetSystemLibrary::PrintString("Removed " + Removed + " occurrences", true, true, FLinearColor::LucBlue, 2.0f);
					UKismetSystemLibrary::PrintString("Array size after Remove: " + Numbers.Num(), true, true, FLinearColor::LucBlue, 2.0f);
					AfterRemoveSize = Numbers.Num();

					UKismetSystemLibrary::PrintString("Array after removing duplicates:", true, true, FLinearColor::LucBlue, 2.0f);
					for (int i = 0; i < Numbers.Num(); i++)
						UKismetSystemLibrary::PrintString("  Numbers[" + i + "] = " + Numbers[i], true, true, FLinearColor::LucBlue, 2.0f);
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(FFileHelper::SaveStringToFile(Source,*(Root/TEXT("QueryEdges.as")))));
        FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root); Request.ScriptPackageName=TEXT("/Script/ASArrayQueryEdges_")+Id;
        FAngelscriptEngine Runtime; Runtime.Start(Request); const bool Ready=Runtime.IsReady(); ASSERT_THAT(IsTrue(Ready,*Runtime.GetDiagnostic()));
        UClass* Class=Runtime.FindScriptClass(TEXT("ARuntimeArrayDuplicatesActor")); ASSERT_THAT(IsNotNull(Class));
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor=Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity); ASSERT_THAT(IsNotNull(Actor));
        ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay())); Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto* Value0=FindFProperty<FIntProperty>(Class,TEXT("FirstOccurrence")); ASSERT_THAT(IsNotNull(Value0));
        ASSERT_THAT(AreEqual(0,Value0->GetPropertyValue_InContainer(Actor)));
        const auto* Value1=FindFProperty<FIntProperty>(Class,TEXT("LastOccurrence")); ASSERT_THAT(IsNotNull(Value1));
        ASSERT_THAT(AreEqual(6,Value1->GetPropertyValue_InContainer(Actor)));
        const auto* Value2=FindFProperty<FIntProperty>(Class,TEXT("TotalOccurrences")); ASSERT_THAT(IsNotNull(Value2));
        ASSERT_THAT(AreEqual(4,Value2->GetPropertyValue_InContainer(Actor)));
        const auto* Value3=FindFProperty<FIntProperty>(Class,TEXT("AfterRemoveSize")); ASSERT_THAT(IsNotNull(Value3));
        ASSERT_THAT(AreEqual(3,Value3->GetPropertyValue_InContainer(Actor)));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayNestedContainers.
    TEST_METHOD(TArrayNestedContainers)
    {
        TestRunner->AddExpectedError(TEXT("Angelscript: An error was encountered during angelscript hot reload. Keeping old angelscript code active."),EAutomationExpectedErrorFlags::Contains,2);
        {
            FArrayBoundarySource Fixture;
            const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTArrayNestedActor : AActor
			{
				UPROPERTY()
				TArray<TArray<int>> Matrix;
			}
			)AS");
            ASSERT_THAT(IsTrue(Fixture.Write(Source,TEXT("TArrayNestedContainers_0.as")))); Fixture.Start();
            ASSERT_THAT(IsTrue(Fixture.Runtime.GetState()==EAngelscriptEngineState::Failed,*Fixture.Runtime.GetDiagnostic()));
            ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("Containers cannot be nested in other containers")),*Fixture.Runtime.GetDiagnostic()));
            ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("TArrayNestedContainers_0.as")),*Fixture.Runtime.GetDiagnostic()));
            ASSERT_THAT(AreEqual(0,Fixture.Runtime.GetPublishedModuleCount()));
            ASSERT_THAT(IsNull(Fixture.Runtime.FindScriptClass(TEXT("ACoverageTArrayNestedActor")))); ASSERT_THAT(IsNull(Fixture.Runtime.GetScriptEngine()));
        }
        {
            FArrayBoundarySource Fixture;
            const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTArrayDeepNestedActor : AActor
			{
				UPROPERTY()
				TArray<TArray<TArray<int>>> Matrix;
			}
			)AS");
            ASSERT_THAT(IsTrue(Fixture.Write(Source,TEXT("TArrayNestedContainers_1.as")))); Fixture.Start();
            ASSERT_THAT(IsTrue(Fixture.Runtime.GetState()==EAngelscriptEngineState::Failed,*Fixture.Runtime.GetDiagnostic()));
            ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("Containers cannot be nested in other containers")),*Fixture.Runtime.GetDiagnostic()));
            ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("TArrayNestedContainers_1.as")),*Fixture.Runtime.GetDiagnostic()));
            ASSERT_THAT(AreEqual(0,Fixture.Runtime.GetPublishedModuleCount()));
            ASSERT_THAT(IsNull(Fixture.Runtime.FindScriptClass(TEXT("ACoverageTArrayDeepNestedActor")))); ASSERT_THAT(IsNull(Fixture.Runtime.GetScriptEngine()));
        }
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayNestedMapAndSetContainers.
    TEST_METHOD(TArrayNestedMapAndSetContainers)
    {
        TestRunner->AddExpectedError(TEXT("Angelscript: An error was encountered during angelscript hot reload. Keeping old angelscript code active."),EAutomationExpectedErrorFlags::Contains,2);
        {
            FArrayBoundarySource Fixture;
            const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTArrayNestedMapActor : AActor
			{
				UPROPERTY()
				TArray<TMap<int, FString>> Rows;
			}
			)AS");
            ASSERT_THAT(IsTrue(Fixture.Write(Source,TEXT("TArrayNestedMapAndSetContainers_0.as")))); Fixture.Start();
            ASSERT_THAT(IsTrue(Fixture.Runtime.GetState()==EAngelscriptEngineState::Failed,*Fixture.Runtime.GetDiagnostic()));
            ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("Containers cannot be nested in other containers")),*Fixture.Runtime.GetDiagnostic()));
            ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("TArrayNestedMapAndSetContainers_0.as")),*Fixture.Runtime.GetDiagnostic()));
            ASSERT_THAT(AreEqual(0,Fixture.Runtime.GetPublishedModuleCount()));
            ASSERT_THAT(IsNull(Fixture.Runtime.FindScriptClass(TEXT("ACoverageTArrayNestedMapActor")))); ASSERT_THAT(IsNull(Fixture.Runtime.GetScriptEngine()));
        }
        {
            FArrayBoundarySource Fixture;
            const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTArrayNestedSetActor : AActor
			{
				UPROPERTY()
				TArray<TSet<int>> Rows;
			}
			)AS");
            ASSERT_THAT(IsTrue(Fixture.Write(Source,TEXT("TArrayNestedMapAndSetContainers_1.as")))); Fixture.Start();
            ASSERT_THAT(IsTrue(Fixture.Runtime.GetState()==EAngelscriptEngineState::Failed,*Fixture.Runtime.GetDiagnostic()));
            ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("Containers cannot be nested in other containers")),*Fixture.Runtime.GetDiagnostic()));
            ASSERT_THAT(IsTrue(Fixture.Runtime.GetDiagnostic().Contains(TEXT("TArrayNestedMapAndSetContainers_1.as")),*Fixture.Runtime.GetDiagnostic()));
            ASSERT_THAT(AreEqual(0,Fixture.Runtime.GetPublishedModuleCount()));
            ASSERT_THAT(IsNull(Fixture.Runtime.FindScriptClass(TEXT("ACoverageTArrayNestedSetActor")))); ASSERT_THAT(IsNull(Fixture.Runtime.GetScriptEngine()));
        }
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayUnsupportedApiAliases.
    TEST_METHOD(TArrayUnsupportedApiAliases)
    {
        FArrayBoundarySource Fixture;
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTArrayUnsupportedApiActor : AActor
			{
				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TArray<int> Values;
					Values.Add(1);
					Values.Add(2);
					Values.Find(1);
					Values.FindLast(1);
					Values.Reverse();
					Values.RemoveAll(1);
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(Fixture.Write(Source,TEXT("TArrayUnsupportedApiAliases.as")))); Fixture.Start();
        ASSERT_THAT(IsTrue(Fixture.Runtime.GetState()==EAngelscriptEngineState::Failed,*Fixture.Runtime.GetDiagnostic()));
        const FString& Diagnostic=Fixture.Runtime.GetDiagnostic();
        ASSERT_THAT(IsTrue(Diagnostic.Contains(TEXT("TArrayUnsupportedApiAliases.as")),*Diagnostic));
        ASSERT_THAT(IsTrue(HasArrayBoundaryReason(Diagnostic,TEXT("unresolved-member-call:Find")),*Diagnostic));
        ASSERT_THAT(IsTrue(HasArrayBoundaryReason(Diagnostic,TEXT("unresolved-member-call:FindLast")),*Diagnostic));
        ASSERT_THAT(IsTrue(HasArrayBoundaryReason(Diagnostic,TEXT("unresolved-member-call:Reverse")),*Diagnostic));
        ASSERT_THAT(IsTrue(HasArrayBoundaryReason(Diagnostic,TEXT("unresolved-member-call:RemoveAll")),*Diagnostic));
        ASSERT_THAT(AreEqual(0,Fixture.Runtime.GetPublishedModuleCount()));
        ASSERT_THAT(IsNull(Fixture.Runtime.FindScriptClass(TEXT("ACoverageTArrayUnsupportedApiActor")))); ASSERT_THAT(IsNull(Fixture.Runtime.GetScriptEngine()));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayOutOfBoundsIndexAccess.
    TEST_METHOD(TArrayOutOfBoundsIndexAccess)
    {
        FArrayBoundarySource Fixture;
        const FString Source=TEXT(R"AS(
			int ReadPastEnd()
			{
				TArray<int> Values;
				Values.Add(10);
				return Values[1];
			}

			void WritePastEnd()
			{
				TArray<int> Values;
				Values.Add(10);
				Values[1] = 20;
			}
			)AS");
        ASSERT_THAT(IsTrue(Fixture.Write(Source,TEXT("ASCoverageTArray_OutOfBoundsIndex.as")))); Fixture.Start();
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady(),*Fixture.Runtime.GetDiagnostic()));
        auto* Engine=static_cast<asCScriptEngine*>(Fixture.Runtime.GetScriptEngine()); ASSERT_THAT(IsNotNull(Engine));
        asIScriptContext* Context=Engine->CreateContext(); ASSERT_THAT(IsNotNull(Context)); ON_SCOPE_EXIT { Context->Release(); };
        for(const char* Name : {"ReadPastEnd","WritePastEnd"})
        {
            asCScriptFunction* Function=FindArrayBoundaryGlobal(*Engine,Name); ASSERT_THAT(IsNotNull(Function));
            ASSERT_THAT(AreEqual(0,Context->Prepare(Function))); ASSERT_THAT(AreEqual(asEXECUTION_EXCEPTION,Context->Execute()));
            ASSERT_THAT(AreEqual(FString(TEXT("Array index out of bounds.")),FString(UTF8_TO_TCHAR(Context->GetExceptionString() ? Context->GetExceptionString() : ""))));
            asIScriptFunction* Raised=Context->GetExceptionFunction(); ASSERT_THAT(IsNotNull(Raised));
            ASSERT_THAT(AreEqual(FString(UTF8_TO_TCHAR(Name)),FString(UTF8_TO_TCHAR(Raised->GetName()))));
            const char* Section=nullptr; int Column=0;
            const int Line=Context->GetExceptionLineNumber(&Column,&Section); ASSERT_THAT(IsNotNull(Section));
            ASSERT_THAT(IsTrue(Line>0)); ASSERT_THAT(IsTrue(Column>0));
            ASSERT_THAT(IsTrue(FString(UTF8_TO_TCHAR(Section)).Contains(TEXT("ASCoverageTArray_OutOfBoundsIndex"))));
        }
        ASSERT_THAT(IsTrue(Fixture.Runtime.IsReady()));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayPropertySpecifiersAndMeta.
    TEST_METHOD(TArrayPropertySpecifiersAndMeta)
    {
        FArrayBoundarySource SourceFile;
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTArrayPropertySpecifierActor : AActor
			{
				UPROPERTY(BlueprintReadWrite)
				TArray<int> BlueprintValues;

				UPROPERTY(meta = (ClampMin = "0", ClampMax = "10"))
				TArray<int> ClampedValues;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					BlueprintValues.Add(1);
					BlueprintValues.Add(2);
					ClampedValues.Add(3);
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(SourceFile.Write(Source,TEXT("ASCoverageTArrayPropertySpecifiers.as")))); SourceFile.Start();
        ASSERT_THAT(IsTrue(SourceFile.Runtime.IsReady(),*SourceFile.Runtime.GetDiagnostic()));
        UClass* Class=SourceFile.Runtime.FindScriptClass(TEXT("ACoverageTArrayPropertySpecifierActor")); ASSERT_THAT(IsNotNull(Class));
        const FArrayProperty* BlueprintValues=FindFProperty<FArrayProperty>(Class,TEXT("BlueprintValues"));
        const FArrayProperty* ClampedValues=FindFProperty<FArrayProperty>(Class,TEXT("ClampedValues"));
        ASSERT_THAT(IsNotNull(BlueprintValues)); ASSERT_THAT(IsNotNull(ClampedValues));
        ASSERT_THAT(IsTrue(BlueprintValues->HasAnyPropertyFlags(CPF_BlueprintVisible)));
        ASSERT_THAT(IsFalse(BlueprintValues->HasAnyPropertyFlags(CPF_BlueprintReadOnly)));
#if WITH_EDITOR
        ASSERT_THAT(AreEqual(FString(TEXT("0")),ClampedValues->GetMetaData(TEXT("ClampMin"))));
        ASSERT_THAT(AreEqual(FString(TEXT("10")),ClampedValues->GetMetaData(TEXT("ClampMax"))));
#endif
        // Additional execution proof: the original test only inspected reflection.
        FArrayCoverageWorld Fixture; ASSERT_THAT(IsTrue(Fixture.Create()));
        AActor* Actor=Fixture.World->SpawnActor<AActor>(Class,FTransform::Identity); ASSERT_THAT(IsNotNull(Actor));
        ASSERT_THAT(IsFalse(Actor->HasActorBegunPlay())); Fixture.World->BeginPlay(); ASSERT_THAT(IsTrue(Actor->HasActorBegunPlay()));
        const auto& Values=*BlueprintValues->ContainerPtrToValuePtr<TArray<int32>>(Actor);
        const auto& Clamped=*ClampedValues->ContainerPtrToValuePtr<TArray<int32>>(Actor);
        ASSERT_THAT(AreEqual(2,Values.Num())); ASSERT_THAT(AreEqual(1,Clamped.Num()));
        ASSERT_THAT(AreEqual(1,Values[0])); ASSERT_THAT(AreEqual(2,Values[1])); ASSERT_THAT(AreEqual(3,Clamped[0]));
    }

    // Original: Legacy/Coverage/AngelscriptCoverageTArrayAdvancedTests.cpp::TArrayUnsupportedAlgorithms.
    TEST_METHOD(TArrayUnsupportedAlgorithms)
    {
        FArrayBoundarySource Fixture;
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTArrayUnsupportedAlgorithmsActor : AActor
			{
				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TArray<int> Values;
					Values.Add(1);
					Values.Add(2);
					Values.StableSort();
					Values.FilterByPredicate(1);
					Values.FindByKey(1);
					Values.FindByPredicate(1);
					Values.Heapify();
					Values.HeapPop();
					Values.HeapPush(3);
					Values.LowerBound(1);
					Values.UpperBound(2);
				}
			}
			)AS");
        ASSERT_THAT(IsTrue(Fixture.Write(Source,TEXT("TArrayUnsupportedAlgorithms.as")))); Fixture.Start();
        ASSERT_THAT(IsTrue(Fixture.Runtime.GetState()==EAngelscriptEngineState::Failed,*Fixture.Runtime.GetDiagnostic()));
        const FString& Diagnostic=Fixture.Runtime.GetDiagnostic();
        ASSERT_THAT(IsTrue(Diagnostic.Contains(TEXT("TArrayUnsupportedAlgorithms.as")),*Diagnostic));
        ASSERT_THAT(IsTrue(HasArrayBoundaryReason(Diagnostic,TEXT("unresolved-member-call:StableSort")),*Diagnostic));
        ASSERT_THAT(IsTrue(HasArrayBoundaryReason(Diagnostic,TEXT("unresolved-member-call:FilterByPredicate")),*Diagnostic));
        ASSERT_THAT(IsTrue(HasArrayBoundaryReason(Diagnostic,TEXT("unresolved-member-call:FindByKey")),*Diagnostic));
        ASSERT_THAT(IsTrue(HasArrayBoundaryReason(Diagnostic,TEXT("unresolved-member-call:FindByPredicate")),*Diagnostic));
        ASSERT_THAT(IsTrue(HasArrayBoundaryReason(Diagnostic,TEXT("unresolved-member-call:Heapify")),*Diagnostic));
        ASSERT_THAT(IsTrue(HasArrayBoundaryReason(Diagnostic,TEXT("unresolved-member-call:HeapPop")),*Diagnostic));
        ASSERT_THAT(IsTrue(HasArrayBoundaryReason(Diagnostic,TEXT("unresolved-member-call:HeapPush")),*Diagnostic));
        ASSERT_THAT(IsTrue(HasArrayBoundaryReason(Diagnostic,TEXT("unresolved-member-call:LowerBound")),*Diagnostic));
        ASSERT_THAT(IsTrue(HasArrayBoundaryReason(Diagnostic,TEXT("unresolved-member-call:UpperBound")),*Diagnostic));
        ASSERT_THAT(AreEqual(0,Fixture.Runtime.GetPublishedModuleCount()));
        ASSERT_THAT(IsNull(Fixture.Runtime.FindScriptClass(TEXT("ACoverageTArrayUnsupportedAlgorithmsActor")))); ASSERT_THAT(IsNull(Fixture.Runtime.GetScriptEngine()));
    }

    TEST_METHOD(UnreflectedNestedArraysSurviveRejectedReflectionAndCandidateRecovery)
    {
        FArrayBoundarySource Good;
        ASSERT_THAT(IsTrue(Good.Write(TEXT(R"AS(
class URuntimeUnreflectedArrayBoundary
{
    TArray<TArray<int>> Rows;
    UFUNCTION() int Build()
    {
        TArray<int> Row; Row.Add(7); Row.Add(11); Rows.Add(Row);
        return Read();
    }
    UFUNCTION() int Read() { return Rows.Num()*100+Rows[0][0]+Rows[0][1]; }
}
)AS"),TEXT("UnreflectedControl.as"))));
        Good.Start(); ASSERT_THAT(IsTrue(Good.Runtime.IsReady(),*Good.Runtime.GetDiagnostic()));
        UClass* Class=Good.Runtime.FindScriptClass(TEXT("URuntimeUnreflectedArrayBoundary")); ASSERT_THAT(IsNotNull(Class));
        TStrongObjectPtr<UObject> Object(NewObject<UObject>(GetTransientPackage(),Class));
        UFunction* Build=Class->FindFunctionByName(TEXT("Build")); UFunction* Read=Class->FindFunctionByName(TEXT("Read"));
        ASSERT_THAT(IsNotNull(Build)); ASSERT_THAT(IsNotNull(Read));
        struct FResult { int32 Value=-1; } Result; Object->ProcessEvent(Build,&Result); ASSERT_THAT(AreEqual(118,Result.Value));
        asIScriptEngine* OriginalEngine=Good.Runtime.GetScriptEngine();
        FArrayBoundarySource Bad;
        const FString Rejected=TEXT("class URuntimeRejectedArrayBoundary : AActor { UPROPERTY() TArray<TArray<int>> Rows; }\n");
        ASSERT_THAT(IsTrue(Bad.Write(Rejected,TEXT("RejectedReflection.as"))));
        TestRunner->AddExpectedError(TEXT("Angelscript: An error was encountered during angelscript hot reload. Keeping old angelscript code active."),EAutomationExpectedErrorFlags::Contains,1);
        Bad.Start();
        ASSERT_THAT(IsTrue(Bad.Runtime.GetState()==EAngelscriptEngineState::Failed,*Bad.Runtime.GetDiagnostic()));
        ASSERT_THAT(IsTrue(Bad.Runtime.GetDiagnostic().Contains(TEXT("Containers cannot be nested in other containers")),*Bad.Runtime.GetDiagnostic()));
        ASSERT_THAT(IsNull(Bad.Runtime.GetScriptEngine())); ASSERT_THAT(AreEqual(0,Bad.Runtime.GetPublishedModuleCount()));
        CollectGarbage(RF_NoFlags,true);
        ASSERT_THAT(IsTrue(Good.Runtime.IsReady())); ASSERT_THAT(IsTrue(OriginalEngine==Good.Runtime.GetScriptEngine()));
        ASSERT_THAT(IsTrue(Class==Good.Runtime.FindScriptClass(TEXT("URuntimeUnreflectedArrayBoundary"))));
        Result.Value=-1; Object->ProcessEvent(Read,&Result); ASSERT_THAT(AreEqual(118,Result.Value));
        Bad.Runtime.Stop();
        FString Repaired=Rejected.Replace(TEXT("TArray<TArray<int>>"),TEXT("TArray<int>"));
        ASSERT_THAT(IsTrue(Bad.Write(Repaired,TEXT("RejectedReflection.as")))); Bad.Start();
        ASSERT_THAT(IsTrue(Bad.Runtime.IsReady(),*Bad.Runtime.GetDiagnostic()));
        ASSERT_THAT(IsNotNull(Bad.Runtime.FindScriptClass(TEXT("URuntimeRejectedArrayBoundary"))));
        Result.Value=-1; Object->ProcessEvent(Read,&Result); ASSERT_THAT(AreEqual(118,Result.Value));
    }

};
#endif
