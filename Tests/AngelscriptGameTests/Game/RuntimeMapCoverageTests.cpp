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
    struct FMapCoverageFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-map-queries")/Id);
        FAngelscriptEngine Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write map coverage script"); return false; }
            FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASMapCoverage_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing map Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASMapCoverage_")+Id)),GetTransientPackage());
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
            if(Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };
}
struct FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using MapCoverage = FBindFixture_RuntimeMapCoverageTests_MapCoverage_0;

    // Original complete script and nine behavioral observations from
    // Legacy/Coverage/AngelscriptCoverageTMapAdvancedTests.cpp::TMapAdvancedOperations.
    void TMapAdvancedOperations()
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

    void FindCopiesFromConstMapsAndPreservesMissingAndAliasedOutputs()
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

    void ExportsPrependSparseSnapshotsAndRetainNativeStringsAfterMapReset()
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
    void TMapIteration()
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

    void MapIteratorsCopyAssignMutateValuesAndReadConstMaps()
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

    // Original complete script and three count / three lookup observations.
    void TMapKeyTypes()
    {
        const FString Source=TEXT(R"AS(
			enum class ETestEnum
			{
				First,
				Second,
				Third
			}

			UCLASS()
			class ACoverageTMapKeyTypesActor : AActor
			{
				UPROPERTY()
				TMap<FString, int> StringKeyMap;

				UPROPERTY()
				TMap<FName, int> NameKeyMap;

				UPROPERTY()
				TMap<ETestEnum, FString> EnumKeyMap;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// FString keys
					StringKeyMap.Add("Alpha", 100);
					StringKeyMap.Add("Beta", 200);
					StringKeyMap.Add("Gamma", 300);

					// FName keys
					NameKeyMap.Add(FName("Red"), 1);
					NameKeyMap.Add(FName("Green"), 2);
					NameKeyMap.Add(FName("Blue"), 3);

					// Enum keys
					EnumKeyMap.Add(ETestEnum::First, "FirstValue");
					EnumKeyMap.Add(ETestEnum::Second, "SecondValue");
					EnumKeyMap.Add(ETestEnum::Third, "ThirdValue");
				}
			}
			)AS");
        FMapCoverageFixture Fixture;
        const bool Started=Fixture.Start(Source,TEXT("ASCoverageTMapKeyTypes.as"),TEXT("ACoverageTMapKeyTypesActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); UClass* Class=Fixture.Actor->GetClass();
        {
            const auto* Map=FindFProperty<FMapProperty>(Class,TEXT("StringKeyMap")); ASSERT_THAT(IsNotNull(Map));
            const auto* Key=CastField<FStrProperty>(Map->KeyProp); ASSERT_THAT(IsNotNull(Key));
            const auto* Value=CastField<FIntProperty>(Map->ValueProp); ASSERT_THAT(IsNotNull(Value));
            FScriptMapHelper Helper(Map,Map->ContainerPtrToValuePtr<void>(Fixture.Actor)); ASSERT_THAT(AreEqual(3,Helper.Num()));
            int32 Found=INDEX_NONE;
            for(int32 I=0;I<Helper.GetMaxIndex();++I) if(Helper.IsValidIndex(I)&&Key->GetPropertyValue(Helper.GetKeyPtr(I))==TEXT("Beta")) { Found=I; break; }
            ASSERT_THAT(IsTrue(Found!=INDEX_NONE)); ASSERT_THAT(AreEqual(200,Value->GetPropertyValue(Helper.GetValuePtr(Found))));
        }
        {
            const auto* Map=FindFProperty<FMapProperty>(Class,TEXT("NameKeyMap")); ASSERT_THAT(IsNotNull(Map));
            const auto* Key=CastField<FNameProperty>(Map->KeyProp); ASSERT_THAT(IsNotNull(Key));
            const auto* Value=CastField<FIntProperty>(Map->ValueProp); ASSERT_THAT(IsNotNull(Value));
            FScriptMapHelper Helper(Map,Map->ContainerPtrToValuePtr<void>(Fixture.Actor)); ASSERT_THAT(AreEqual(3,Helper.Num()));
            int32 Found=INDEX_NONE;
            for(int32 I=0;I<Helper.GetMaxIndex();++I) if(Helper.IsValidIndex(I)&&Key->GetPropertyValue(Helper.GetKeyPtr(I))==FName(TEXT("Green"))) { Found=I; break; }
            ASSERT_THAT(IsTrue(Found!=INDEX_NONE)); ASSERT_THAT(AreEqual(2,Value->GetPropertyValue(Helper.GetValuePtr(Found))));
        }
        {
            const auto* Map=FindFProperty<FMapProperty>(Class,TEXT("EnumKeyMap")); ASSERT_THAT(IsNotNull(Map));
            const auto* Enum=CastField<FEnumProperty>(Map->KeyProp);
            const FNumericProperty* Key=Enum?Enum->GetUnderlyingProperty():CastField<FNumericProperty>(Map->KeyProp); ASSERT_THAT(IsNotNull(Key)); ASSERT_THAT(IsTrue(Key->IsInteger()));
            const auto* Value=CastField<FStrProperty>(Map->ValueProp); ASSERT_THAT(IsNotNull(Value));
            FScriptMapHelper Helper(Map,Map->ContainerPtrToValuePtr<void>(Fixture.Actor)); ASSERT_THAT(AreEqual(3,Helper.Num()));
            int32 Found=INDEX_NONE;
            for(int32 I=0;I<Helper.GetMaxIndex();++I) if(Helper.IsValidIndex(I)&&Key->GetSignedIntPropertyValue(Helper.GetKeyPtr(I))==1) { Found=I; break; }
            ASSERT_THAT(IsTrue(Found!=INDEX_NONE)); ASSERT_THAT(AreEqual(FString(TEXT("SecondValue")),Value->GetPropertyValue(Helper.GetValuePtr(Found))));
        }
    }

    void TMapValueTypes()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTMapValueTypesActor : AActor
			{
				UPROPERTY()
				TMap<int, FVector> IntToVectorMap;

				UPROPERTY()
				FVector FirstVectorValue;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// FVector values
					IntToVectorMap.Add(1, FVector(1.0, 2.0, 3.0));
					IntToVectorMap.Add(2, FVector(4.0, 5.0, 6.0));
					IntToVectorMap.Add(3, FVector(7.0, 8.0, 9.0));
					FirstVectorValue = IntToVectorMap[1];
				}
			}
			)AS");
        FMapCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("ASCoverageTMapValueTypes.as"),TEXT("ACoverageTMapValueTypesActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); UClass* Class=Fixture.Actor->GetClass();
        const auto* Map=FindFProperty<FMapProperty>(Class,TEXT("IntToVectorMap")); ASSERT_THAT(IsNotNull(Map));
        FScriptMapHelper Helper(Map,Map->ContainerPtrToValuePtr<void>(Fixture.Actor)); ASSERT_THAT(AreEqual(3,Helper.Num()));
        const auto* First=FindFProperty<FStructProperty>(Class,TEXT("FirstVectorValue")); ASSERT_THAT(IsNotNull(First));
        ASSERT_THAT(AreEqual(static_cast<int32>(sizeof(FVector)),First->Struct->GetStructureSize()));
        ASSERT_THAT(IsTrue(First->ContainerPtrToValuePtr<FVector>(Fixture.Actor)->Equals(FVector(1.0,2.0,3.0),0.001)));
        const FString Nested=TEXT(R"AS(
			UCLASS()
			class ACoverageTMapArrayValueActor : AActor
			{
				UPROPERTY()
				TMap<FString, TArray<int>> StringToArrayMap;
			}
			)AS");
        TestRunner->AddExpectedError(TEXT("Angelscript: An error was encountered during angelscript hot reload. Keeping old angelscript code active."),EAutomationExpectedErrorFlags::Contains,1);
        FMapCoverageFixture Rejected; const bool NestedStarted=Rejected.Start(Nested,TEXT("ASCoverageTMap_ArrayValueUnsupported.as"),TEXT("ACoverageTMapArrayValueActor"));
        ASSERT_THAT(IsFalse(NestedStarted)); ASSERT_THAT(IsFalse(Rejected.Runtime.IsReady()));
        ASSERT_THAT(IsTrue(Rejected.Error.Contains(TEXT("Containers cannot be nested in other containers")),*Rejected.Error));
        ASSERT_THAT(IsNull(Rejected.Runtime.FindScriptClass(TEXT("ACoverageTMapArrayValueActor"))));
    }

    void TMapUserStructValues()
    {
        const FString Source=TEXT(R"AS(
			USTRUCT()
			struct FCoverageTMapPayload
			{
				UPROPERTY()
				int Score = 0;

				UPROPERTY()
				FString Label;

				UPROPERTY()
				bool bComplete = false;
			}

			UCLASS()
			class ACoverageTMapUserStructValuesActor : AActor
			{
				UPROPERTY()
				TMap<int, FCoverageTMapPayload> StructValues;

				UPROPERTY()
				FCoverageTMapPayload FoundPayload;

				UPROPERTY()
				FCoverageTMapPayload OverwrittenPayload;

				UPROPERTY()
				bool bFoundPayload = false;

				UPROPERTY()
				int PayloadCount = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					FCoverageTMapPayload First;
					First.Score = 11;
					First.Label = "First";
					First.bComplete = false;

					FCoverageTMapPayload Second;
					Second.Score = 22;
					Second.Label = "Second";
					Second.bComplete = true;

					FCoverageTMapPayload Replacement;
					Replacement.Score = 33;
					Replacement.Label = "Replacement";
					Replacement.bComplete = true;

					StructValues.Add(1, First);
					StructValues.Add(2, Second);
					bFoundPayload = StructValues.Find(2, FoundPayload);

					StructValues.Add(1, Replacement);
					OverwrittenPayload = StructValues[1];
					PayloadCount = StructValues.Num();
				}
			}
			)AS");
        FMapCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("ASCoverageTMapUserStructValues.as"),TEXT("ACoverageTMapUserStructValuesActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); UClass* Class=Fixture.Actor->GetClass();
        const auto* Map=FindFProperty<FMapProperty>(Class,TEXT("StructValues")); ASSERT_THAT(IsNotNull(Map));
        ASSERT_THAT(IsNotNull(CastField<FIntProperty>(Map->KeyProp))); ASSERT_THAT(IsNotNull(CastField<FStructProperty>(Map->ValueProp)));
        FScriptMapHelper Helper(Map,Map->ContainerPtrToValuePtr<void>(Fixture.Actor)); ASSERT_THAT(AreEqual(2,Helper.Num()));
        const auto* Count=FindFProperty<FIntProperty>(Class,TEXT("PayloadCount")); ASSERT_THAT(IsNotNull(Count)); ASSERT_THAT(AreEqual(2,Count->GetPropertyValue_InContainer(Fixture.Actor)));
        const auto* Found=FindFProperty<FBoolProperty>(Class,TEXT("bFoundPayload")); ASSERT_THAT(IsNotNull(Found)); ASSERT_THAT(IsTrue(Found->GetPropertyValue_InContainer(Fixture.Actor)));
        struct FExpectedPayload { const TCHAR* Name; int32 Score; const TCHAR* Label; };
        const FExpectedPayload Expected[]={{TEXT("FoundPayload"),22,TEXT("Second")},{TEXT("OverwrittenPayload"),33,TEXT("Replacement")}};
        for(const auto& Want:Expected)
        {
            const auto* Payload=FindFProperty<FStructProperty>(Class,Want.Name); ASSERT_THAT(IsNotNull(Payload));
            const auto* Score=FindFProperty<FIntProperty>(Payload->Struct,TEXT("Score")); ASSERT_THAT(IsNotNull(Score));
            const auto* Label=FindFProperty<FStrProperty>(Payload->Struct,TEXT("Label")); ASSERT_THAT(IsNotNull(Label));
            const auto* Complete=FindFProperty<FBoolProperty>(Payload->Struct,TEXT("bComplete")); ASSERT_THAT(IsNotNull(Complete));
            const void* Address=Payload->ContainerPtrToValuePtr<void>(Fixture.Actor);
            ASSERT_THAT(AreEqual(Want.Score,Score->GetPropertyValue_InContainer(Address)));
            ASSERT_THAT(AreEqual(FString(Want.Label),Label->GetPropertyValue_InContainer(Address)));
            ASSERT_THAT(IsTrue(Complete->GetPropertyValue_InContainer(Address)));
        }
    }

    void SourceStructNativeCopyPreservesHiddenPropertiesAndShutdownCleanup()
    {
        const FString Source=TEXT(R"AS(
USTRUCT()
struct FNativeCopyPayload
{
    UPROPERTY() int Score=7;
    UPROPERTY() FString Label;
    int Hidden=9;
}
UCLASS()
class ANativeStructCopyActor : AActor
{
    UPROPERTY() FNativeCopyPayload Value;
    UFUNCTION(BlueprintOverride) void BeginPlay()
    {
        Value.Score=41; Value.Label="native-reflection-copy"; Value.Hidden=22;
    }
}
)AS");
        FMapCoverageFixture Fixture;
        const bool Started=Fixture.Start(Source,TEXT("NativeStructCopy.as"),TEXT("ANativeStructCopyActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        const auto* Value=FindFProperty<FStructProperty>(Fixture.Actor->GetClass(),TEXT("Value")); ASSERT_THAT(IsNotNull(Value));
        auto* Struct=Cast<UASStruct>(Value->Struct); ASSERT_THAT(IsNotNull(Struct));
        auto* Type=static_cast<asCObjectType*>(Struct->ScriptType); ASSERT_THAT(IsNotNull(Type));
        const auto* Score=FindFProperty<FIntProperty>(Struct,TEXT("Score")); ASSERT_THAT(IsNotNull(Score));
        const auto* Label=FindFProperty<FStrProperty>(Struct,TEXT("Label")); ASSERT_THAT(IsNotNull(Label));

        // Existing struct publication generates hidden FProperties even for
        // fields without UPROPERTY, so inspect the established hidden flags.
        const auto* Hidden=FindFProperty<FIntProperty>(Struct,TEXT("Hidden")); ASSERT_THAT(IsNotNull(Hidden));
        ASSERT_THAT(IsFalse(Hidden->HasAnyPropertyFlags(CPF_BlueprintVisible)));
        auto* NativeOps=Struct->GetCppStructOps(); ASSERT_THAT(IsNotNull(NativeOps));
        int32 HiddenOffset=INDEX_NONE;
        for(asUINT Index=0;Index<Type->properties.GetLength();++Index)
            if(Type->properties[Index]->name=="Hidden") HiddenOffset=Type->properties[Index]->byteOffset;
        ASSERT_THAT(IsTrue(HiddenOffset>=int32(sizeof(asSValueTypeTag))));
        FStructOnScope A(Struct),B(Struct);
        ASSERT_THAT(AreEqual(7,Score->GetPropertyValue_InContainer(A.GetStructMemory())));
        ASSERT_THAT(AreEqual(9,*reinterpret_cast<const int32*>(A.GetStructMemory()+HiddenOffset)));
        Struct->CopyScriptStruct(A.GetStructMemory(),Value->ContainerPtrToValuePtr<void>(Fixture.Actor));
        // Call the native override itself: UE cannot substitute a property-copy fallback.
        ASSERT_THAT(IsTrue(NativeOps->Copy(B.GetStructMemory(),A.GetStructMemory(),1)));
        Label->SetPropertyValue_InContainer(A.GetStructMemory(),FString::ChrN(512,TCHAR('Z')));
        *reinterpret_cast<int32*>(A.GetStructMemory()+HiddenOffset)=99;
        ASSERT_THAT(AreEqual(41,Score->GetPropertyValue_InContainer(B.GetStructMemory())));
        ASSERT_THAT(AreEqual(FString(TEXT("native-reflection-copy")),Label->GetPropertyValue_InContainer(B.GetStructMemory())));
        ASSERT_THAT(AreEqual(22,*reinterpret_cast<const int32*>(B.GetStructMemory()+HiddenOffset)));
        ASSERT_THAT(IsTrue(asValueTypeFromTag(A.GetStructMemory())==Type));
        ASSERT_THAT(IsTrue(asValueTypeFromTag(B.GetStructMemory())==Type));
        Fixture.Runtime.Stop();
        ASSERT_THAT(IsFalse(Fixture.Runtime.IsReady()));
        ASSERT_THAT(IsTrue(asValueTypeFromTag(B.GetStructMemory())==Type));
        // A and B now leave scope after public runtime routes have retired.
        // Their native string storage and SDK lifetime leases must still drain.
    }

    void MapEnumKeysExportIntoOwnedSortableReflectedArrays()
    {
        const FString Source=TEXT(R"AS(
enum class EMapExportKey { First,Second,Third }
class AMapEnumExportActor : AActor
{
    UPROPERTY() TArray<EMapExportKey> Keys;
    UPROPERTY() int Count;
    UPROPERTY() int Sum;
    UPROPERTY() int IteratedSum;
    UPROPERTY() bool Found;
    UPROPERTY() bool CopyIndependent;
    UFUNCTION(BlueprintOverride) void BeginPlay()
    {
        TMap<EMapExportKey,int> Map; Map.Add(EMapExportKey::Third,30); Map.Add(EMapExportKey::First,10); Map.Add(EMapExportKey::Second,20);
        Map.Remove(EMapExportKey::First); Map.Add(EMapExportKey::First,10); Map.GetKeys(Keys);
        TArray<EMapExportKey> Copy=Keys; Copy.Sort(); Keys.Reset();
        Found=Copy.Contains(EMapExportKey::Second)&&Copy.FindIndex(EMapExportKey::Third)==2;
        CopyIndependent=Copy[0]==EMapExportKey::First&&Copy[2]==EMapExportKey::Third;
        Count=Copy.Num(); for(int I=0;I<Copy.Num();++I) Sum+=Map[Copy[I]];
        const TMap<EMapExportKey,int>& ReadOnly=Map; auto It=ReadOnly.Iterator();
        while(It.CanProceed) { It.Proceed(); IteratedSum+=ReadOnly[It.GetKey()]; }
        Keys=Copy;
    }
}
)AS");
        FMapCoverageFixture Fixture; const bool Started=Fixture.Start(Source,TEXT("MapEnumExport.as"),TEXT("AMapEnumExportActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error)); UClass* Class=Fixture.Actor->GetClass();
        for(const auto& Pair:{TPair<const TCHAR*,int32>{TEXT("Count"),3},{TEXT("Sum"),60},{TEXT("IteratedSum"),60}})
        {const auto* Value=FindFProperty<FIntProperty>(Class,Pair.Key);ASSERT_THAT(IsNotNull(Value));ASSERT_THAT(AreEqual(Pair.Value,Value->GetPropertyValue_InContainer(Fixture.Actor)));}
        for(const TCHAR* Name:{TEXT("Found"),TEXT("CopyIndependent")})
        {const auto* Value=FindFProperty<FBoolProperty>(Class,Name);ASSERT_THAT(IsNotNull(Value));ASSERT_THAT(IsTrue(Value->GetPropertyValue_InContainer(Fixture.Actor),Name));}
        const auto* Array=FindFProperty<FArrayProperty>(Class,TEXT("Keys"));ASSERT_THAT(IsNotNull(Array));
        const auto* Enum=CastField<FEnumProperty>(Array->Inner);
        const FNumericProperty* Key=Enum?Enum->GetUnderlyingProperty():CastField<FNumericProperty>(Array->Inner);ASSERT_THAT(IsNotNull(Key));ASSERT_THAT(IsTrue(Key->IsInteger()));
        FScriptArrayHelper Helper(Array,Array->ContainerPtrToValuePtr<void>(Fixture.Actor));ASSERT_THAT(AreEqual(3,Helper.Num()));
        for(int32 I=0;I<3;++I)ASSERT_THAT(AreEqual(static_cast<int64>(I),Key->GetSignedIntPropertyValue(Helper.GetRawPtr(I))));
    }


    void CheckMapInt(UObject* Object,const TCHAR* Name,int32 Expected)
    { const auto* Property=FindFProperty<FIntProperty>(Object->GetClass(),Name); ASSERT_THAT(IsNotNull(Property)); ASSERT_THAT(AreEqual(Expected,Property->GetPropertyValue_InContainer(Object),Name)); }
    void CheckMapBool(UObject* Object,const TCHAR* Name,bool Expected)
    { const auto* Property=FindFProperty<FBoolProperty>(Object->GetClass(),Name); ASSERT_THAT(IsNotNull(Property)); ASSERT_THAT(AreEqual(Expected,Property->GetPropertyValue_InContainer(Object),Name)); }
    void CheckMapString(UObject* Object,const TCHAR* Name,const TCHAR* Expected)
    { const auto* Property=FindFProperty<FStrProperty>(Object->GetClass(),Name); ASSERT_THAT(IsNotNull(Property)); ASSERT_THAT(AreEqual(FString(Expected),Property->GetPropertyValue_InContainer(Object),Name)); }
    void CheckMapArrayCount(UObject* Object,const TCHAR* Name,int32 Expected)
    { const auto* Property=FindFProperty<FArrayProperty>(Object->GetClass(),Name); ASSERT_THAT(IsNotNull(Property)); FScriptArrayHelper Array(Property,Property->ContainerPtrToValuePtr<void>(Object)); ASSERT_THAT(AreEqual(Expected,Array.Num(),Name)); }
    bool HasMapBoundaryReason(const FString& Diagnostic,const FString& Reason)
    {
        TArray<FString> Lines; Diagnostic.ParseIntoArrayLines(Lines);
        const FString Marker=TEXT(":")+Reason;

        for(const FString& Line:Lines)
        {
            const int32 Begin=Line.Find(Marker,ESearchCase::CaseSensitive);
            const int32 End=Begin+Marker.Len();
            if(Begin!=INDEX_NONE&&(End==Line.Len()||FChar::IsWhitespace(Line[End]))) return true;
        }
        return false;
    }

    // Original overwrite, removal, Contains and exported-array observations.
    void TMapOverwriteRemoveContainsKeysValues()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTMapOverwriteLookupActor : AActor
			{
				UPROPERTY()
				TMap<int, FString> Values;

				UPROPERTY()
				FString OverwrittenValue;

				UPROPERTY()
				bool bContainsOverwrittenKey = false;

				UPROPERTY()
				bool bRemovedExistingKey = false;

				UPROPERTY()
				bool bRemovedMissingKey = true;

				UPROPERTY()
				bool bContainsRemovedKey = true;

				UPROPERTY()
				TArray<int> Keys;

				UPROPERTY()
				TArray<FString> OutValues;

				UPROPERTY()
				int FinalSize = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Values.Add(1, "One");
					Values.Add(2, "Two");
					Values.Add(2, "TwoUpdated");
					Values.Add(3, "Three");

					bContainsOverwrittenKey = Values.Contains(2);
					Values.Find(2, OverwrittenValue);

					bRemovedExistingKey = Values.Remove(1);
					bRemovedMissingKey = Values.Remove(99);
					bContainsRemovedKey = Values.Contains(1);

					Values.GetKeys(Keys);
					Values.GetValues(OutValues);
					FinalSize = Values.Num();
				}
			}
			)AS");
        FMapCoverageFixture Fixture;
        const bool Started=Fixture.Start(Source,TEXT("ASCoverageTMapOverwriteLookup.as"),TEXT("ACoverageTMapOverwriteLookupActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckMapBool(Fixture.Actor,TEXT("bContainsOverwrittenKey"),true);
        CheckMapString(Fixture.Actor,TEXT("OverwrittenValue"),TEXT("TwoUpdated"));
        CheckMapBool(Fixture.Actor,TEXT("bRemovedExistingKey"),true);
        CheckMapBool(Fixture.Actor,TEXT("bRemovedMissingKey"),false);
        CheckMapBool(Fixture.Actor,TEXT("bContainsRemovedKey"),false);
        CheckMapInt(Fixture.Actor,TEXT("FinalSize"),2);
        CheckMapArrayCount(Fixture.Actor,TEXT("Keys"),2);
        CheckMapArrayCount(Fixture.Actor,TEXT("OutValues"),2);
    }
    void TMapFindOrAdd()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTMapFindOrAddActor : AActor
			{
				UPROPERTY()
				TMap<int, int> CounterMap;

				UPROPERTY()
				int InitialSize = 0;

				UPROPERTY()
				int FinalSize = 0;

				UPROPERTY()
				int Key10Value = 0;

				UPROPERTY()
				int Key20Value = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					// Pre-populate with one entry
					CounterMap.Add(10, 100);
					InitialSize = CounterMap.Num();

					// FindOrAdd on existing key - should return reference to existing value
					CounterMap.FindOrAdd(10) += 50;

					// FindOrAdd on non-existent key - should add default (0) and return reference
					CounterMap.FindOrAdd(20) += 200;

					FinalSize = CounterMap.Num();
					Key10Value = CounterMap[10];
					Key20Value = CounterMap[20];
				}
			}
			)AS");
        FMapCoverageFixture Fixture;
        const bool Started=Fixture.Start(Source,TEXT("ASCoverageTMapFindOrAdd.as"),TEXT("ACoverageTMapFindOrAddActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckMapInt(Fixture.Actor,TEXT("InitialSize"),1);
        CheckMapInt(Fixture.Actor,TEXT("FinalSize"),2);
        CheckMapInt(Fixture.Actor,TEXT("Key10Value"),150);
        CheckMapInt(Fixture.Actor,TEXT("Key20Value"),200);
    }
    void TMapRemoveOperations()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTMapRemoveActor : AActor
			{
				UPROPERTY()
				int InitialSize;

				UPROPERTY()
				int AfterRemoveSize;

				UPROPERTY()
				int AfterEmptySize;

				UPROPERTY()
				bool bRemovedExisting;

				UPROPERTY()
				bool bContainsRemovedKey;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("=== TMap Remove Operations Test ===");

					TMap<int, FString> Items;
					Items.Add(1, "One");
					Items.Add(2, "Two");
					Items.Add(3, "Three");
					Items.Add(4, "Four");
					Items.Add(5, "Five");

					Print("Initial map size: " + Items.Num());
					InitialSize = Items.Num();

					// Test Remove - returns whether the key was removed.
					bool bRemoved = Items.Remove(3);
					Print("Removed key 3: " + bRemoved);
					Print("Size after Remove: " + Items.Num());
					bRemovedExisting = bRemoved;
					AfterRemoveSize = Items.Num();

					// Verify key no longer exists
					bool HasThree = Items.Contains(3);
					Print("Contains(3) after Remove: " + HasThree);
					bContainsRemovedKey = HasThree;

					// Test Empty
					Items.Empty();
					Print("Size after Empty: " + Items.Num());
					AfterEmptySize = Items.Num();
				}
			}
			)AS");
        FMapCoverageFixture Fixture;
        const bool Started=Fixture.Start(Source,TEXT("ASCoverageTMapRemove.as"),TEXT("ACoverageTMapRemoveActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckMapInt(Fixture.Actor,TEXT("InitialSize"),5);
        CheckMapBool(Fixture.Actor,TEXT("bRemovedExisting"),true);
        CheckMapBool(Fixture.Actor,TEXT("bContainsRemovedKey"),false);
        CheckMapInt(Fixture.Actor,TEXT("AfterRemoveSize"),4);
        CheckMapInt(Fixture.Actor,TEXT("AfterEmptySize"),0);
    }
    void TMapWithArrayValues()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTMapArrayValuesActor : AActor
			{
				UPROPERTY()
				TMap<int, TArray<int>> Groups;
			}
			)AS");
        TestRunner->AddExpectedError(TEXT("Angelscript: An error was encountered during angelscript hot reload. Keeping old angelscript code active."),EAutomationExpectedErrorFlags::Contains,1);
        FMapCoverageFixture Fixture;
        const bool Started=Fixture.Start(Source,TEXT("ASCoverageTMapArrayValuesUnsupported.as"),TEXT("ACoverageTMapArrayValuesActor"));
        ASSERT_THAT(IsFalse(Started)); ASSERT_THAT(IsFalse(Fixture.Runtime.IsReady()));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("Containers cannot be nested in other containers")),*Fixture.Error));
        ASSERT_THAT(IsNull(Fixture.Runtime.FindScriptClass(TEXT("ACoverageTMapArrayValuesActor"))));
    }
    void TMapEdgeCases()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTMapEdgeCasesActor : AActor
			{
				UPROPERTY()
				int EmptySize;

				UPROPERTY()
				int ContainsResult;

				UPROPERTY()
				int SingleEntrySize;

				UPROPERTY()
				bool bRemovedFromEmpty;

				UPROPERTY()
				int AfterSingleRemoveSize;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Print("=== TMap Edge Cases Test ===");

					// Test empty map operations
					TMap<int, FString> EmptyMap;
					Print("Empty map size: " + EmptyMap.Num());
					EmptySize = EmptyMap.Num();

					bool HasKey = EmptyMap.Contains(5);
					Print("Contains(5) in empty map: " + HasKey);
					ContainsResult = HasKey ? 1 : 0;

					// Remove from empty map (should not crash)
					bool bRemoved = EmptyMap.Remove(5);
					Print("Remove(5) from empty map returned: " + bRemoved);
					bRemovedFromEmpty = bRemoved;

					// Test single entry map
					TMap<int, FString> SingleMap;
					SingleMap.Add(42, "Answer");
					Print("Single entry map size: " + SingleMap.Num());
					SingleEntrySize = SingleMap.Num();

					// Remove the only entry
					SingleMap.Remove(42);
					Print("After removing only entry: " + SingleMap.Num());
					AfterSingleRemoveSize = SingleMap.Num();
				}
			}
			)AS");
        FMapCoverageFixture Fixture;
        const bool Started=Fixture.Start(Source,TEXT("ASCoverageTMapEdgeCases.as"),TEXT("ACoverageTMapEdgeCasesActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckMapInt(Fixture.Actor,TEXT("EmptySize"),0);
        CheckMapInt(Fixture.Actor,TEXT("ContainsResult"),0);
        CheckMapBool(Fixture.Actor,TEXT("bRemovedFromEmpty"),false);
        CheckMapInt(Fixture.Actor,TEXT("SingleEntrySize"),1);
        CheckMapInt(Fixture.Actor,TEXT("AfterSingleRemoveSize"),0);
    }
    void TMapUnsupportedApiAliases()
    {
        const FString Source=TEXT(R"AS(
			UCLASS()
			class ACoverageTMapUnsupportedApiActor : AActor
			{
				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TMap<int, FString> Values;
					TMap<int, FString> Other;
					TArray<int> Keys;
					TArray<FString> OutValues;
					Values.Add(1, "One");
					Values.GenerateKeyArray(Keys);
					Values.GenerateValueArray(OutValues);
					Values.FindRef(1);
					Values.FindChecked(1);
					Values.Reserve(8);
					Values.Shrink();
					Values.Append(Other);
					Values.FilterByPredicate(1);
				}
			}
			)AS");
        FMapCoverageFixture Fixture;
        const bool Started=Fixture.Start(Source,TEXT("ASCoverageTMapUnsupportedApiAliases.as"),TEXT("ACoverageTMapUnsupportedApiActor"));
        ASSERT_THAT(IsFalse(Started)); ASSERT_THAT(IsTrue(Fixture.Runtime.GetState()==EAngelscriptEngineState::Failed,*Fixture.Error));
        ASSERT_THAT(IsTrue(Fixture.Error.Contains(TEXT("ASCoverageTMapUnsupportedApiAliases.as")),*Fixture.Error));
        for(const TCHAR* Method:{TEXT("GenerateKeyArray"),TEXT("GenerateValueArray"),TEXT("FindRef"),TEXT("FindChecked"),TEXT("Reserve"),TEXT("Shrink"),TEXT("Append"),TEXT("FilterByPredicate")})
        { ASSERT_THAT(IsTrue(HasMapBoundaryReason(Fixture.Error,FString(TEXT("unresolved-member-call:"))+Method),*Fixture.Error)); }
        ASSERT_THAT(AreEqual(0,Fixture.Runtime.GetPublishedModuleCount()));
        ASSERT_THAT(IsNull(Fixture.Runtime.FindScriptClass(TEXT("ACoverageTMapUnsupportedApiActor"))));
        ASSERT_THAT(IsNull(Fixture.Runtime.GetScriptEngine()));
    }


    void FindOrAddOwnsNativeDefaultsAndPreservesExistingValues()
    {
        const FString Source=TEXT(R"AS(
UCLASS()
class AFindOrAddStringsActor:AActor
{
    UPROPERTY() TMap<int,FString> Values;
    UPROPERTY() FString Existing;
    UPROPERTY() FString Inserted;
    UPROPERTY() FString DefaultSnapshot;
    UPROPERTY() bool EmptyDefault=false;
    UPROPERTY() int Count=0;
    UFUNCTION(BlueprintOverride) void BeginPlay()
    {
        Values.Add(1,"existing");
        Existing=Values.FindOrAdd(1,"ignored");
        EmptyDefault=Values.FindOrAdd(2).IsEmpty();
        Values.FindOrAdd(2)="changed-default";
        DefaultSnapshot=Values[2];
        FString Supplied="provided";
        Inserted=Values.FindOrAdd(3,Supplied);
        Supplied="changed-source";
        Values.FindOrAdd(3,"ignored")+="!";
        Count=Values.Num();
    }
}
)AS");
        FMapCoverageFixture Fixture;
        const bool Started=Fixture.Start(Source,TEXT("FindOrAddStrings.as"),TEXT("AFindOrAddStringsActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckMapString(Fixture.Actor,TEXT("Existing"),TEXT("existing"));
        CheckMapString(Fixture.Actor,TEXT("Inserted"),TEXT("provided"));
        CheckMapString(Fixture.Actor,TEXT("DefaultSnapshot"),TEXT("changed-default"));
        CheckMapBool(Fixture.Actor,TEXT("EmptyDefault"),true);
        CheckMapInt(Fixture.Actor,TEXT("Count"),3);
        const auto* Map=FindFProperty<FMapProperty>(Fixture.Actor->GetClass(),TEXT("Values")); ASSERT_THAT(IsNotNull(Map));
        const auto* Key=CastField<FIntProperty>(Map->KeyProp); ASSERT_THAT(IsNotNull(Key));
        const auto* Value=CastField<FStrProperty>(Map->ValueProp); ASSERT_THAT(IsNotNull(Value));
        FScriptMapHelper Values(Map,Map->ContainerPtrToValuePtr<void>(Fixture.Actor));
        int32 Found=INDEX_NONE;
        for(int32 I=0;I<Values.GetMaxIndex();++I)if(Values.IsValidIndex(I)&&Key->GetPropertyValue(Values.GetKeyPtr(I))==3){Found=I;break;}
        ASSERT_THAT(IsTrue(Found!=INDEX_NONE));
        ASSERT_THAT(AreEqual(FString(TEXT("provided!")),Value->GetPropertyValue(Values.GetValuePtr(Found))));
    }
    void FindOrAddConstructsSourceStructDefaultsAndKeepsIndependentCopies()
    {
        const FString Source=TEXT(R"AS(
USTRUCT()
struct FFindOrAddPayload
{
    UPROPERTY() int Score=7;
    UPROPERTY() FString Label;
}
UCLASS()
class AFindOrAddPayloadActor:AActor
{
    UPROPERTY() TMap<int,FFindOrAddPayload> Values;
    UPROPERTY() FFindOrAddPayload Copied;
    UPROPERTY() int InitialScore=0;
    UPROPERTY() int Count=0;
    UPROPERTY() bool EmptyLabel=false;
    UFUNCTION(BlueprintOverride) void BeginPlay()
    {
        InitialScore=Values.FindOrAdd(10).Score;
        EmptyLabel=Values[10].Label.IsEmpty();
        Values.FindOrAdd(10).Label="constructed";
        Copied=Values[10];
        Values.FindOrAdd(10).Score=9;
        Count=Values.Num();
    }
}
)AS");
        FMapCoverageFixture Fixture;
        const bool Started=Fixture.Start(Source,TEXT("FindOrAddPayload.as"),TEXT("AFindOrAddPayloadActor"));
        ASSERT_THAT(IsTrue(Started,*Fixture.Error));
        CheckMapInt(Fixture.Actor,TEXT("InitialScore"),7);
        CheckMapInt(Fixture.Actor,TEXT("Count"),1);
        CheckMapBool(Fixture.Actor,TEXT("EmptyLabel"),true);
        const auto* Copied=FindFProperty<FStructProperty>(Fixture.Actor->GetClass(),TEXT("Copied")); ASSERT_THAT(IsNotNull(Copied));
        const auto* Score=FindFProperty<FIntProperty>(Copied->Struct,TEXT("Score")); ASSERT_THAT(IsNotNull(Score));
        const auto* Label=FindFProperty<FStrProperty>(Copied->Struct,TEXT("Label")); ASSERT_THAT(IsNotNull(Label));
        const void* Copy=Copied->ContainerPtrToValuePtr<void>(Fixture.Actor);
        ASSERT_THAT(AreEqual(7,Score->GetPropertyValue_InContainer(Copy)));
        ASSERT_THAT(AreEqual(FString(TEXT("constructed")),Label->GetPropertyValue_InContainer(Copy)));
        const auto* Map=FindFProperty<FMapProperty>(Fixture.Actor->GetClass(),TEXT("Values")); ASSERT_THAT(IsNotNull(Map));
        FScriptMapHelper Values(Map,Map->ContainerPtrToValuePtr<void>(Fixture.Actor));
        ASSERT_THAT(AreEqual(1,Values.Num()));
        int32 Found=INDEX_NONE;for(int32 I=0;I<Values.GetMaxIndex();++I)if(Values.IsValidIndex(I)){Found=I;break;}
        ASSERT_THAT(IsTrue(Found!=INDEX_NONE));
        ASSERT_THAT(AreEqual(9,Score->GetPropertyValue_InContainer(Values.GetValuePtr(Found))));
    }

};

TEST_CASE("AngelscriptBind.Game.MapCoverage.TMapAdvancedOperations", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.TMapAdvancedOperations();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.FindCopiesFromConstMapsAndPreservesMissingAndAliasedOutputs", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.FindCopiesFromConstMapsAndPreservesMissingAndAliasedOutputs();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.ExportsPrependSparseSnapshotsAndRetainNativeStringsAfterMapReset", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.ExportsPrependSparseSnapshotsAndRetainNativeStringsAfterMapReset();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.TMapIteration", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.TMapIteration();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.MapIteratorsCopyAssignMutateValuesAndReadConstMaps", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.MapIteratorsCopyAssignMutateValuesAndReadConstMaps();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.TMapKeyTypes", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.TMapKeyTypes();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.TMapValueTypes", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.TMapValueTypes();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.TMapUserStructValues", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.TMapUserStructValues();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.SourceStructNativeCopyPreservesHiddenPropertiesAndShutdownCleanup", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.SourceStructNativeCopyPreservesHiddenPropertiesAndShutdownCleanup();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.MapEnumKeysExportIntoOwnedSortableReflectedArrays", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.MapEnumKeysExportIntoOwnedSortableReflectedArrays();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.TMapOverwriteRemoveContainsKeysValues", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.TMapOverwriteRemoveContainsKeysValues();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.TMapFindOrAdd", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.TMapFindOrAdd();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.TMapRemoveOperations", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.TMapRemoveOperations();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.TMapWithArrayValues", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.TMapWithArrayValues();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.TMapEdgeCases", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.TMapEdgeCases();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.TMapUnsupportedApiAliases", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.TMapUnsupportedApiAliases();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.FindOrAddOwnsNativeDefaultsAndPreservesExistingValues", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.FindOrAddOwnsNativeDefaultsAndPreservesExistingValues();
}
TEST_CASE("AngelscriptBind.Game.MapCoverage.FindOrAddConstructsSourceStructDefaultsAndKeepsIndependentCopies", "[Game][MapCoverage]")
{
	FBindFixture_RuntimeMapCoverageTests_MapCoverage_0 FixtureInstance;
	FixtureInstance.FindOrAddConstructsSourceStructDefaultsAndKeepsIndependentCopies();
}

#endif
