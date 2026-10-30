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
    struct FMapCoverageFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-map-queries")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write map coverage script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASMapCoverage_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing map Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASMapCoverage_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing map coverage World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set map coverage GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FMapCoverageFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };
}
TEST_CLASS_WITH_FLAGS(MapCoverage,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Original complete script and nine behavioral observations from
    // Legacy/Coverage/AngelscriptCoverageTMapAdvancedTests.cpp::TMapAdvancedOperations.
    TEST_METHOD(TMapAdvancedOperations)
    {
        FMapCoverageFixture Fixture;
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTMapAdvancedActor : AActor
			{
				UPROPERTY()
				TMap<int, FString> TestMap;

				UPROPERTY()
				bool bFoundKey = false;

				UPROPERTY()
				FString FoundValue;

				UPROPERTY()
				bool bRemovedKey = false;

				UPROPERTY()
				bool bContainsRemovedKey = true;

				UPROPERTY()
				TArray<int> Keys;

				UPROPERTY()
				TArray<FString> Values;

				UPROPERTY()
				FString IndexAccessValue;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Setup test data
					TestMap.Add(1, "One");
					TestMap.Add(2, "Two");
					TestMap.Add(3, "Three");
					TestMap.Add(4, "Four");

					// Test Find() - copies the value to an out parameter.
					bFoundKey = TestMap.Find(2, FoundValue);

					// Test Remove()
					bRemovedKey = TestMap.Remove(3);
					bContainsRemovedKey = TestMap.Contains(3);

					// Test GetKeys()
					TestMap.GetKeys(Keys);

					// Test GetValues()
					TestMap.GetValues(Values);

					// Test index access (Map[Key])
					IndexAccessValue = TestMap[1];

					// Add a new key after index-read coverage.
					TestMap.Add(5, "Five");
				}
			}
			)AS");
        const bool Started=Fixture.Start(Source,TEXT("ASCoverageTMapAdvanced.as"),TEXT("ACoverageTMapAdvancedActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); UClass* Class=Fixture.Actor->GetClass();
        const auto* Found=FindFProperty<FBoolProperty>(Class,TEXT("bFoundKey")); ASSERT_THAT(IsNotNull(Found));
        const auto* FoundValue=FindFProperty<FStrProperty>(Class,TEXT("FoundValue")); ASSERT_THAT(IsNotNull(FoundValue));
        const auto* Removed=FindFProperty<FBoolProperty>(Class,TEXT("bRemovedKey")); ASSERT_THAT(IsNotNull(Removed));
        const auto* Contains=FindFProperty<FBoolProperty>(Class,TEXT("bContainsRemovedKey")); ASSERT_THAT(IsNotNull(Contains));
        const auto* Map=FindFProperty<FMapProperty>(Class,TEXT("TestMap")); ASSERT_THAT(IsNotNull(Map));
        const auto* Keys=FindFProperty<FArrayProperty>(Class,TEXT("Keys")); ASSERT_THAT(IsNotNull(Keys));
        const auto* Values=FindFProperty<FArrayProperty>(Class,TEXT("Values")); ASSERT_THAT(IsNotNull(Values));
        const auto* Index=FindFProperty<FStrProperty>(Class,TEXT("IndexAccessValue")); ASSERT_THAT(IsNotNull(Index));
        ASSERT_THAT(IsTrue(Found->GetPropertyValue_InContainer(Fixture.Actor)));
        ASSERT_THAT(AreEqual(FString(TEXT("Two")),FoundValue->GetPropertyValue_InContainer(Fixture.Actor)));
        ASSERT_THAT(IsTrue(Removed->GetPropertyValue_InContainer(Fixture.Actor)));
        ASSERT_THAT(IsFalse(Contains->GetPropertyValue_InContainer(Fixture.Actor)));
        const auto& NativeMap=*Map->ContainerPtrToValuePtr<TMap<int32,FString>>(Fixture.Actor);
        ASSERT_THAT(AreEqual(4,NativeMap.Num()));
        ASSERT_THAT(AreEqual(3,Keys->ContainerPtrToValuePtr<TArray<int32>>(Fixture.Actor)->Num()));
        ASSERT_THAT(AreEqual(3,Values->ContainerPtrToValuePtr<TArray<FString>>(Fixture.Actor)->Num()));
        ASSERT_THAT(AreEqual(FString(TEXT("One")),Index->GetPropertyValue_InContainer(Fixture.Actor)));
        const FString* Added=NativeMap.Find(5); ASSERT_THAT(IsNotNull(Added)); ASSERT_THAT(AreEqual(FString(TEXT("Five")),*Added));
    }

    TEST_METHOD(FindCopiesFromConstMapsAndPreservesMissingAndAliasedOutputs)
    {
        const FString Source=TEXT(R"AS(
class ARuntimeMapLookupActor : AActor
{
    UPROPERTY() bool Found;
    UPROPERTY() bool Missing;
    UPROPERTY() bool Aliased;
    UPROPERTY() FString Copy;
    UPROPERTY() FString AfterMissing;
    UPROPERTY() FString SourceValue;
    UFUNCTION(BlueprintOverride) void BeginPlay()
    {
        TMap<int,FString> Map; Map.Add(1,"Alpha"); Map.Add(2,"Beta");
        const TMap<int,FString>& ReadOnly=Map;
        FString Output="seed"; Found=ReadOnly.Find(1,Output); Copy=Output;
        Missing=ReadOnly.Find(99,Output); AfterMissing=Output;
        Aliased=ReadOnly.Find(1,Map[1]);
        Map[1]="Changed"; SourceValue=Map[1];
    }
}
)AS");
        FMapCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("MapLookup.as"),TEXT("ARuntimeMapLookupActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); UClass* Class=Fixture.Actor->GetClass();
        for(const TCHAR* Name : {TEXT("Found"),TEXT("Aliased")})
        { const auto* Value=FindFProperty<FBoolProperty>(Class,Name); ASSERT_THAT(IsNotNull(Value)); ASSERT_THAT(IsTrue(Value->GetPropertyValue_InContainer(Fixture.Actor))); }
        const auto* Missing=FindFProperty<FBoolProperty>(Class,TEXT("Missing")); ASSERT_THAT(IsNotNull(Missing)); ASSERT_THAT(IsFalse(Missing->GetPropertyValue_InContainer(Fixture.Actor)));
        for(const TCHAR* Name : {TEXT("Copy"),TEXT("AfterMissing")})
        { const auto* Value=FindFProperty<FStrProperty>(Class,Name); ASSERT_THAT(IsNotNull(Value)); ASSERT_THAT(AreEqual(FString(TEXT("Alpha")),Value->GetPropertyValue_InContainer(Fixture.Actor))); }
        const auto* Changed=FindFProperty<FStrProperty>(Class,TEXT("SourceValue")); ASSERT_THAT(IsNotNull(Changed));
        ASSERT_THAT(AreEqual(FString(TEXT("Changed")),Changed->GetPropertyValue_InContainer(Fixture.Actor)));
    }

    TEST_METHOD(ExportsPrependSparseSnapshotsAndRetainNativeStringsAfterMapReset)
    {
        const FString Source=TEXT(R"AS(
class ARuntimeMapExportsActor : AActor
{
    UPROPERTY() TArray<int> Keys;
    UPROPERTY() TArray<FString> Values;
    UPROPERTY() bool Paired=true;
    UPROPERTY() bool SourceUnchanged;
    UFUNCTION(BlueprintOverride) void BeginPlay()
    {
        TMap<int,FString> Map;
        Map.Add(1,"One"); Map.Add(2,"Two"); Map.Add(3,"Three"); Map.Add(4,"Four"); Map.Remove(2);
        const TMap<int,FString>& ReadOnly=Map;
        Keys.Add(99); Values.Add("sentinel"); ReadOnly.GetKeys(Keys); ReadOnly.GetValues(Values);
        for(int i=0;i<Map.Num();i++) if(Values[i]!=Map[Keys[i]]) Paired=false;
        SourceUnchanged=Map.Num()==3 && !Map.Contains(2);
        Map.Reset(); ReadOnly.GetKeys(Keys); ReadOnly.GetValues(Values);
    }
}
)AS");
        FMapCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("MapExports.as"),TEXT("ARuntimeMapExportsActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); UClass* Class=Fixture.Actor->GetClass();
        for(const TCHAR* Name : {TEXT("Paired"),TEXT("SourceUnchanged")})
        { const auto* Value=FindFProperty<FBoolProperty>(Class,Name); ASSERT_THAT(IsNotNull(Value)); ASSERT_THAT(IsTrue(Value->GetPropertyValue_InContainer(Fixture.Actor))); }
        CollectGarbage(RF_NoFlags,true);
        const auto* KeyProperty=FindFProperty<FArrayProperty>(Class,TEXT("Keys")); ASSERT_THAT(IsNotNull(KeyProperty));
        const auto* ValueProperty=FindFProperty<FArrayProperty>(Class,TEXT("Values")); ASSERT_THAT(IsNotNull(ValueProperty));
        const auto& Keys=*KeyProperty->ContainerPtrToValuePtr<TArray<int32>>(Fixture.Actor);
        const auto& Values=*ValueProperty->ContainerPtrToValuePtr<TArray<FString>>(Fixture.Actor);
        ASSERT_THAT(AreEqual(4,Keys.Num())); ASSERT_THAT(AreEqual(4,Values.Num()));
        ASSERT_THAT(AreEqual(99,Keys[3])); ASSERT_THAT(AreEqual(FString(TEXT("sentinel")),Values[3]));
        ASSERT_THAT(IsTrue(Keys.Contains(1)&&Keys.Contains(3)&&Keys.Contains(4)));
        ASSERT_THAT(IsTrue(Values.Contains(TEXT("One"))&&Values.Contains(TEXT("Three"))&&Values.Contains(TEXT("Four"))));
    }
    // Original: Legacy/Coverage/AngelscriptCoverageTMapAdvancedTests.cpp::TMapIteration.
    TEST_METHOD(TMapIteration)
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTMapIterationActor : AActor
			{
				UPROPERTY()
				TMap<int, FString> TestMap;

				UPROPERTY()
				int KeySum = 0;

				UPROPERTY()
				FString ConcatenatedValues;

				UPROPERTY()
				int IterationCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TestMap.Add(10, "A");
					TestMap.Add(20, "B");
					TestMap.Add(30, "C");

					// Test explicit iterator over key-value pairs.
					TMapIterator<int, FString> It = TestMap.Iterator();
					while (It.CanProceed)
					{
						It.Proceed();
						KeySum += It.GetKey();
						ConcatenatedValues += It.GetValue();
						IterationCount++;
					}
				}
			}
			)AS");
        FMapCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("ASCoverageTMapIteration.as"),TEXT("ACoverageTMapIterationActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); UClass* Class=Fixture.Actor->GetClass();
        const auto* Sum=FindFProperty<FIntProperty>(Class,TEXT("KeySum")); ASSERT_THAT(IsNotNull(Sum));
        const auto* Count=FindFProperty<FIntProperty>(Class,TEXT("IterationCount")); ASSERT_THAT(IsNotNull(Count));
        const auto* Text=FindFProperty<FStrProperty>(Class,TEXT("ConcatenatedValues")); ASSERT_THAT(IsNotNull(Text));
        ASSERT_THAT(AreEqual(60,Sum->GetPropertyValue_InContainer(Fixture.Actor)));
        ASSERT_THAT(AreEqual(3,Count->GetPropertyValue_InContainer(Fixture.Actor)));
        const FString Values=Text->GetPropertyValue_InContainer(Fixture.Actor);
        ASSERT_THAT(AreEqual(3,Values.Len()));
        ASSERT_THAT(IsTrue(Values.Contains(TEXT("A"))&&Values.Contains(TEXT("B"))&&Values.Contains(TEXT("C"))));
    }

    TEST_METHOD(MapIteratorsCopyAssignMutateValuesAndReadConstMaps)
    {
        const FString Source=TEXT(R"AS(
class ARuntimeMapIteratorActor : AActor
{
    UPROPERTY() bool CopiesAgree;
    UPROPERTY() int Sum;
    UPROPERTY() int Count;
    UPROPERTY() int AfterScopeCount;
    UFUNCTION(BlueprintOverride) void BeginPlay()
    {
        TMap<int,int> Map; Map.Add(2,20); Map.Add(4,40);
        {
            TMapIterator<int,int> It=Map.Iterator(); TMapIterator<int,int> Copy=It;
            It.Proceed(); Copy.Proceed(); CopiesAgree=It.GetKey()==Copy.GetKey()&&It.GetValue()==Copy.GetValue();
            Map[It.GetKey()]+=0; It.GetValue()+=10; It.SetValue(It.GetValue()+1); Copy=It;
            CopiesAgree=CopiesAgree&&Copy.GetValue()==It.GetValue();
        }
        {
            const TMap<int,int>& ReadOnly=Map; TMapConstIterator<int,int> It=ReadOnly.Iterator();
            while(It.CanProceed) { It.Proceed(); Sum+=It.GetValue(); Count+=1; }
        }
        Map.Add(9,90); AfterScopeCount=Map.Num();
    }
}
)AS");
        FMapCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("MapIteratorCopies.as"),TEXT("ARuntimeMapIteratorActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); UClass* Class=Fixture.Actor->GetClass();
        const auto* Copies=FindFProperty<FBoolProperty>(Class,TEXT("CopiesAgree")); ASSERT_THAT(IsNotNull(Copies)); ASSERT_THAT(IsTrue(Copies->GetPropertyValue_InContainer(Fixture.Actor)));
        for(const auto& Pair : {TPair<const TCHAR*,int32>{TEXT("Sum"),71},{TEXT("Count"),2},{TEXT("AfterScopeCount"),3}})
        { const auto* Value=FindFProperty<FIntProperty>(Class,Pair.Key); ASSERT_THAT(IsNotNull(Value)); ASSERT_THAT(AreEqual(Pair.Value,Value->GetPropertyValue_InContainer(Fixture.Actor))); }
    }

};
#endif
