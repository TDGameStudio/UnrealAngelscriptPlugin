#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "Bindings/RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;

struct FBindFixture_RuntimeUStructDefaultsCoverageTests_UStructDefaultsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UStructDefaultsCoverage = FBindFixture_RuntimeUStructDefaultsCoverageTests_UStructDefaultsCoverage_0;

	static UClass* CompileStructDefaultsActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginStructDefaultsActorPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Find the Runtime for actor BeginPlay"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}


	void UStructDefaultValueTypeMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UENUM(BlueprintType)
			enum EStructDefaultState
			{
				None,
				Ready,
				Complete
			}

			USTRUCT(BlueprintType)
			struct FStructDefaultValueMatrix
			{
				UPROPERTY()
				bool bEnabled = true;

				UPROPERTY()
				int Count = 17;

				UPROPERTY()
				double Weight = 2.5;

				UPROPERTY()
				FString Label = "DefaultLabel";

				UPROPERTY()
				FName Tag = FName("DefaultTag");

				UPROPERTY()
				EStructDefaultState State = EStructDefaultState::Ready;

				UPROPERTY()
				FVector Location = FVector(1, 2, 3);

				UPROPERTY()
				FRotator Rotation = FRotator(10, 20, 30);

				UPROPERTY()
				FVector2D Screen = FVector2D(4, 5);

				UPROPERTY()
				FColor Color = FColor(10, 20, 30, 40);

				UPROPERTY()
				FLinearColor LinearColor = FLinearColor(0.1, 0.2, 0.3, 0.4);

				UPROPERTY()
				AActor ActorRef;

				UPROPERTY()
				TArray<int> Numbers;

				UPROPERTY()
				TMap<FName, int> Scores;

				UPROPERTY()
				TSet<FName> Tags;
			}

			UCLASS()
			class ACoverageStructDefaultValueActor : AActor
			{
				UPROPERTY()
				FStructDefaultValueMatrix Data;

				UPROPERTY()
				int RuntimeEmptyContainerMask = 0;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (Data.Numbers.Num() == 0)
					{
						RuntimeEmptyContainerMask |= 1;
					}

					if (Data.Scores.Num() == 0)
					{
						RuntimeEmptyContainerMask |= 2;
					}

					if (Data.Tags.Num() == 0)
					{
						RuntimeEmptyContainerMask |= 4;
					}

					if (Data.ActorRef == nullptr)
					{
						RuntimeEmptyContainerMask |= 8;
					}
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructDefaultsActorClass(Runtime, TEXT("ASCoverageUStructDefaultValueTypeMatrix.as"), Source, TEXT("ACoverageStructDefaultValueActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct default-value matrix actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UObject* ClassDefaultObject = ScriptClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(ClassDefaultObject, TEXT("UStruct default-value actor should expose a CDO")));
		if (ClassDefaultObject == nullptr)
		{
			return;
		}

		FStructProperty* DataProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("Data"));
		ASSERT_THAT(IsNotNull(DataProperty, TEXT("Data should reflect as a default-value struct property")));
		if (DataProperty == nullptr || DataProperty->Struct == nullptr)
		{
			return;
		}

		void* DataAddress = DataProperty->ContainerPtrToValuePtr<void>(ClassDefaultObject);
		ASSERT_THAT(IsNotNull(DataAddress, TEXT("CDO should store Data struct memory")));
		if (DataAddress == nullptr)
		{
			return;
		}

		UScriptStruct* DefaultStruct = DataProperty->Struct;
		FBoolProperty* EnabledProperty = FindFProperty<FBoolProperty>(DefaultStruct, TEXT("bEnabled"));
		FIntProperty* CountProperty = FindFProperty<FIntProperty>(DefaultStruct, TEXT("Count"));
		FDoubleProperty* WeightProperty = FindFProperty<FDoubleProperty>(DefaultStruct, TEXT("Weight"));
		FStrProperty* LabelProperty = FindFProperty<FStrProperty>(DefaultStruct, TEXT("Label"));
		FNameProperty* TagProperty = FindFProperty<FNameProperty>(DefaultStruct, TEXT("Tag"));
		FEnumProperty* StateProperty = FindFProperty<FEnumProperty>(DefaultStruct, TEXT("State"));
		FStructProperty* LocationProperty = FindFProperty<FStructProperty>(DefaultStruct, TEXT("Location"));
		FStructProperty* RotationProperty = FindFProperty<FStructProperty>(DefaultStruct, TEXT("Rotation"));
		FStructProperty* ScreenProperty = FindFProperty<FStructProperty>(DefaultStruct, TEXT("Screen"));
		FStructProperty* ColorProperty = FindFProperty<FStructProperty>(DefaultStruct, TEXT("Color"));
		FStructProperty* LinearColorProperty = FindFProperty<FStructProperty>(DefaultStruct, TEXT("LinearColor"));
		FObjectProperty* ActorRefProperty = FindFProperty<FObjectProperty>(DefaultStruct, TEXT("ActorRef"));
		FArrayProperty* NumbersProperty = FindFProperty<FArrayProperty>(DefaultStruct, TEXT("Numbers"));
		FMapProperty* ScoresProperty = FindFProperty<FMapProperty>(DefaultStruct, TEXT("Scores"));
		FSetProperty* TagsProperty = FindFProperty<FSetProperty>(DefaultStruct, TEXT("Tags"));

		ASSERT_THAT(IsNotNull(EnabledProperty, TEXT("bool default member should reflect")));
		ASSERT_THAT(IsNotNull(CountProperty, TEXT("int default member should reflect")));
		ASSERT_THAT(IsNotNull(WeightProperty, TEXT("double default member should reflect")));
		ASSERT_THAT(IsNotNull(LabelProperty, TEXT("FString default member should reflect")));
		ASSERT_THAT(IsNotNull(TagProperty, TEXT("FName default member should reflect")));
		ASSERT_THAT(IsNotNull(StateProperty, TEXT("enum default member should reflect")));
		ASSERT_THAT(IsNotNull(LocationProperty, TEXT("FVector default member should reflect")));
		ASSERT_THAT(IsNotNull(RotationProperty, TEXT("FRotator default member should reflect")));
		ASSERT_THAT(IsNotNull(ScreenProperty, TEXT("FVector2D default member should reflect")));
		ASSERT_THAT(IsNotNull(ColorProperty, TEXT("FColor default member should reflect")));
		ASSERT_THAT(IsNotNull(LinearColorProperty, TEXT("FLinearColor default member should reflect")));
		ASSERT_THAT(IsNotNull(ActorRefProperty, TEXT("AActor null default member should reflect")));
		ASSERT_THAT(IsNotNull(NumbersProperty, TEXT("TArray default member should reflect")));
		ASSERT_THAT(IsNotNull(ScoresProperty, TEXT("TMap default member should reflect")));
		ASSERT_THAT(IsNotNull(TagsProperty, TEXT("TSet default member should reflect")));
		if (EnabledProperty == nullptr || CountProperty == nullptr || WeightProperty == nullptr
			|| LabelProperty == nullptr || TagProperty == nullptr || StateProperty == nullptr
			|| LocationProperty == nullptr || RotationProperty == nullptr || ScreenProperty == nullptr
			|| ColorProperty == nullptr || LinearColorProperty == nullptr || ActorRefProperty == nullptr
			|| NumbersProperty == nullptr || ScoresProperty == nullptr || TagsProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(EnabledProperty->GetPropertyValue_InContainer(DataAddress),
			TEXT("bool default should propagate to the CDO")));
		ASSERT_THAT(AreEqual(17, CountProperty->GetPropertyValue_InContainer(DataAddress),
			TEXT("int default should propagate to the CDO")));
		ASSERT_THAT(IsNear(2.5, WeightProperty->GetPropertyValue_InContainer(DataAddress), 0.0001,
			TEXT("double default should propagate to the CDO")));
		ASSERT_THAT(AreEqual(FString(TEXT("DefaultLabel")), LabelProperty->GetPropertyValue_InContainer(DataAddress),
			TEXT("FString default should propagate to the CDO")));
		ASSERT_THAT(AreEqual(FName(TEXT("DefaultTag")), TagProperty->GetPropertyValue_InContainer(DataAddress),
			TEXT("FName default should propagate to the CDO")));

		const void* StateAddress = StateProperty->ContainerPtrToValuePtr<void>(DataAddress);
		ASSERT_THAT(AreEqual(1LL, StateProperty->GetUnderlyingProperty()->GetSignedIntPropertyValue(StateAddress),
			TEXT("enum default should propagate to the CDO")));

		const FVector& LocationValue = *LocationProperty->ContainerPtrToValuePtr<FVector>(DataAddress);
		ASSERT_THAT(IsTrue(LocationValue.Equals(FVector(1, 2, 3), 0.001),
			TEXT("FVector default should propagate to the CDO")));
		const FRotator& RotationValue = *RotationProperty->ContainerPtrToValuePtr<FRotator>(DataAddress);
		ASSERT_THAT(IsTrue(RotationValue.Equals(FRotator(10, 20, 30), 0.001),
			TEXT("FRotator default should propagate to the CDO")));
		const FVector2D& ScreenValue = *ScreenProperty->ContainerPtrToValuePtr<FVector2D>(DataAddress);
		ASSERT_THAT(IsTrue(ScreenValue.Equals(FVector2D(4, 5), 0.001),
			TEXT("FVector2D default should propagate to the CDO")));
		const FColor& ColorValue = *ColorProperty->ContainerPtrToValuePtr<FColor>(DataAddress);
		ASSERT_THAT(AreEqual(FColor(10, 20, 30, 40), ColorValue,
			TEXT("FColor default should propagate to the CDO")));
		const FLinearColor& LinearColorValue = *LinearColorProperty->ContainerPtrToValuePtr<FLinearColor>(DataAddress);
		ASSERT_THAT(IsTrue(LinearColorValue.Equals(FLinearColor(0.1f, 0.2f, 0.3f, 0.4f), 0.001f),
			TEXT("FLinearColor default should propagate to the CDO")));
		ASSERT_THAT(IsNull(ActorRefProperty->GetObjectPropertyValue_InContainer(DataAddress),
			TEXT("UObject reference should default to null inside USTRUCT")));

		FScriptArrayHelper NumbersHelper(NumbersProperty, NumbersProperty->ContainerPtrToValuePtr<void>(DataAddress));
		FScriptMapHelper ScoresHelper(ScoresProperty, ScoresProperty->ContainerPtrToValuePtr<void>(DataAddress));
		FScriptSetHelper TagsHelper(TagsProperty, TagsProperty->ContainerPtrToValuePtr<void>(DataAddress));
		ASSERT_THAT(AreEqual(0, NumbersHelper.Num(), TEXT("TArray member should default to empty on the CDO")));
		ASSERT_THAT(AreEqual(0, ScoresHelper.Num(), TEXT("TMap member should default to empty on the CDO")));
		ASSERT_THAT(AreEqual(0, TagsHelper.Num(), TEXT("TSet member should default to empty on the CDO")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct default-value actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructDefaultsActorPlay(Runtime, *Actor)));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("RuntimeEmptyContainerMask"), 15,
			TEXT("runtime default checks should see empty containers and null references"))));
	}
};

TEST_CASE("AngelscriptBind.Game.UStructDefaultsCoverage.UStructDefaultValueTypeMatrix", "[Game][UStructDefaultsCoverage]")
{
	FBindFixture_RuntimeUStructDefaultsCoverageTests_UStructDefaultsCoverage_0 FixtureInstance;
	FixtureInstance.UStructDefaultValueTypeMatrix();
}


#endif
