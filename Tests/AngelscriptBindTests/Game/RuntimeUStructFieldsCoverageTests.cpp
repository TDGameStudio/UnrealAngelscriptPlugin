#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Bindings/RuntimePreprocessorTestUtils.h"
#include "GameFramework/Actor.h"

#if WITH_ANGELSCRIPT_TESTS

using namespace AngelscriptPreprocessorTestUtils;

struct FBindFixture_RuntimeUStructFieldsCoverageTests_UStructFieldsCoverage_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UStructFieldsCoverage = FBindFixture_RuntimeUStructFieldsCoverageTests_UStructFieldsCoverage_0;

	static UClass* CompileStructFieldsActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	static bool BeginStructFieldsActorPlay(FRuntimeLiteralFixture& Runtime, AActor& Actor)
	{
		auto* Owner = FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
		if (!Runtime.Test.TestNotNull(TEXT("Find the Runtime for actor BeginPlay"), Owner)) return false;
		FAngelscriptEngineScope Scope(*Owner, &Actor);
		if (!Actor.HasActorBegunPlay()) Actor.DispatchBeginPlay();
		return Actor.HasActorBegunPlay();
	}


	static bool ExpectPropertyFlags(
		const FProperty* Property,
		EPropertyFlags RequiredFlags)
	{
		return Property != nullptr && Property->HasAllPropertyFlags(RequiredFlags);
	}

	void UStructPropertySpecifierFlagMatrix()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UCLASS()
			class UCoverageStructInstancedObject : UObject
			{
				UPROPERTY()
				int Value = 0;
			}

			USTRUCT(BlueprintType)
			struct FStructPropertySpecifierMatrix
			{
				UPROPERTY(VisibleAnywhere)
				int VisibleValue = 1;

				UPROPERTY(VisibleDefaultsOnly)
				int VisibleDefaultValue = 2;

				UPROPERTY(VisibleInstanceOnly)
				int VisibleInstanceValue = 3;

				UPROPERTY(EditAnywhere)
				int EditAnywhereValue = 4;

				UPROPERTY(EditDefaultsOnly)
				int EditDefaultValue = 5;

				UPROPERTY(EditInstanceOnly)
				int EditInstanceValue = 6;

				UPROPERTY(NotEditable)
				int NotEditableValue = 7;

				UPROPERTY(EditConst)
				int EditConstValue = 8;

				UPROPERTY(AdvancedDisplay)
				int AdvancedValue = 9;

				UPROPERTY(Config)
				int ConfigValue = 10;

				UPROPERTY(AssetRegistrySearchable)
				int SearchableValue = 11;

				UPROPERTY(SkipSerialization)
				int SkipSerializedValue = 12;

				UPROPERTY(NoClear)
				AActor NoClearActor;

				UPROPERTY(Transient)
				int TransientValue = 13;

				UPROPERTY(SaveGame)
				int SaveGameValue = 14;

				UPROPERTY(EditFixedSize)
				TArray<int> FixedArray;

				UPROPERTY(Instanced)
				UCoverageStructInstancedObject InlineObject;
			}

			UCLASS()
			class ACoverageStructPropertySpecifierActor : AActor
			{
				UPROPERTY()
				FStructPropertySpecifierMatrix Data;
			}
			)AS");
		UClass* ScriptClass = CompileStructFieldsActorClass(Runtime, TEXT("ASCoverageUStructPropertySpecifierFlagMatrix.as"), Source, TEXT("ACoverageStructPropertySpecifierActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct property-specifier actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FStructProperty* DataProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("Data"));
		ASSERT_THAT(IsNotNull(DataProperty, TEXT("Data should reflect as a generated struct property")));
		if (DataProperty == nullptr || DataProperty->Struct == nullptr)
		{
			return;
		}

		UScriptStruct* MatrixStruct = DataProperty->Struct;
		FIntProperty* VisibleValue = FindFProperty<FIntProperty>(MatrixStruct, TEXT("VisibleValue"));
		FIntProperty* VisibleDefaultValue = FindFProperty<FIntProperty>(MatrixStruct, TEXT("VisibleDefaultValue"));
		FIntProperty* VisibleInstanceValue = FindFProperty<FIntProperty>(MatrixStruct, TEXT("VisibleInstanceValue"));
		FIntProperty* EditAnywhereValue = FindFProperty<FIntProperty>(MatrixStruct, TEXT("EditAnywhereValue"));
		FIntProperty* EditDefaultValue = FindFProperty<FIntProperty>(MatrixStruct, TEXT("EditDefaultValue"));
		FIntProperty* EditInstanceValue = FindFProperty<FIntProperty>(MatrixStruct, TEXT("EditInstanceValue"));
		FIntProperty* NotEditableValue = FindFProperty<FIntProperty>(MatrixStruct, TEXT("NotEditableValue"));
		FIntProperty* EditConstValue = FindFProperty<FIntProperty>(MatrixStruct, TEXT("EditConstValue"));
		FIntProperty* AdvancedValue = FindFProperty<FIntProperty>(MatrixStruct, TEXT("AdvancedValue"));
		FIntProperty* ConfigValue = FindFProperty<FIntProperty>(MatrixStruct, TEXT("ConfigValue"));
		FIntProperty* SearchableValue = FindFProperty<FIntProperty>(MatrixStruct, TEXT("SearchableValue"));
		FIntProperty* SkipSerializedValue = FindFProperty<FIntProperty>(MatrixStruct, TEXT("SkipSerializedValue"));
		FObjectProperty* NoClearActor = FindFProperty<FObjectProperty>(MatrixStruct, TEXT("NoClearActor"));
		FIntProperty* TransientValue = FindFProperty<FIntProperty>(MatrixStruct, TEXT("TransientValue"));
		FIntProperty* SaveGameValue = FindFProperty<FIntProperty>(MatrixStruct, TEXT("SaveGameValue"));
		FArrayProperty* FixedArray = FindFProperty<FArrayProperty>(MatrixStruct, TEXT("FixedArray"));
		FObjectProperty* InlineObject = FindFProperty<FObjectProperty>(MatrixStruct, TEXT("InlineObject"));

		ASSERT_THAT(IsNotNull(VisibleValue, TEXT("VisibleAnywhere member should reflect")));
		ASSERT_THAT(IsNotNull(VisibleDefaultValue, TEXT("VisibleDefaultsOnly member should reflect")));
		ASSERT_THAT(IsNotNull(VisibleInstanceValue, TEXT("VisibleInstanceOnly member should reflect")));
		ASSERT_THAT(IsNotNull(EditAnywhereValue, TEXT("EditAnywhere member should reflect")));
		ASSERT_THAT(IsNotNull(EditDefaultValue, TEXT("EditDefaultsOnly member should reflect")));
		ASSERT_THAT(IsNotNull(EditInstanceValue, TEXT("EditInstanceOnly member should reflect")));
		ASSERT_THAT(IsNotNull(NotEditableValue, TEXT("NotEditable member should reflect")));
		ASSERT_THAT(IsNotNull(EditConstValue, TEXT("EditConst member should reflect")));
		ASSERT_THAT(IsNotNull(AdvancedValue, TEXT("AdvancedDisplay member should reflect")));
		ASSERT_THAT(IsNotNull(ConfigValue, TEXT("Config member should reflect")));
		ASSERT_THAT(IsNotNull(SearchableValue, TEXT("AssetRegistrySearchable member should reflect")));
		ASSERT_THAT(IsNotNull(SkipSerializedValue, TEXT("SkipSerialization member should reflect")));
		ASSERT_THAT(IsNotNull(NoClearActor, TEXT("NoClear object member should reflect")));
		ASSERT_THAT(IsNotNull(TransientValue, TEXT("Transient member should reflect")));
		ASSERT_THAT(IsNotNull(SaveGameValue, TEXT("SaveGame member should reflect")));
		ASSERT_THAT(IsNotNull(FixedArray, TEXT("EditFixedSize array member should reflect")));
		ASSERT_THAT(IsNotNull(InlineObject, TEXT("Instanced object member should reflect")));
		if (VisibleValue == nullptr || VisibleDefaultValue == nullptr || VisibleInstanceValue == nullptr
			|| EditAnywhereValue == nullptr || EditDefaultValue == nullptr || EditInstanceValue == nullptr
			|| NotEditableValue == nullptr || EditConstValue == nullptr || AdvancedValue == nullptr
			|| ConfigValue == nullptr || SearchableValue == nullptr || SkipSerializedValue == nullptr
			|| NoClearActor == nullptr || TransientValue == nullptr || SaveGameValue == nullptr
			|| FixedArray == nullptr || InlineObject == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ExpectPropertyFlags(VisibleValue, CPF_Edit | CPF_EditConst),
			TEXT("VisibleAnywhere should set edit visibility plus EditConst")));
		ASSERT_THAT(IsTrue(ExpectPropertyFlags(VisibleDefaultValue, CPF_Edit | CPF_EditConst | CPF_DisableEditOnInstance),
			TEXT("VisibleDefaultsOnly should disable instance editing")));
		ASSERT_THAT(IsTrue(ExpectPropertyFlags(VisibleInstanceValue, CPF_Edit | CPF_EditConst | CPF_DisableEditOnTemplate),
			TEXT("VisibleInstanceOnly should disable template editing")));
		ASSERT_THAT(IsTrue(ExpectPropertyFlags(EditAnywhereValue, CPF_Edit),
			TEXT("EditAnywhere should set CPF_Edit")));
		ASSERT_THAT(IsFalse(EditAnywhereValue->HasAnyPropertyFlags(CPF_DisableEditOnInstance | CPF_DisableEditOnTemplate),
			TEXT("EditAnywhere should not disable instance or template editing")));
		ASSERT_THAT(IsTrue(ExpectPropertyFlags(EditDefaultValue, CPF_Edit | CPF_DisableEditOnInstance),
			TEXT("EditDefaultsOnly should disable instance editing")));
		ASSERT_THAT(IsTrue(ExpectPropertyFlags(EditInstanceValue, CPF_Edit | CPF_DisableEditOnTemplate),
			TEXT("EditInstanceOnly should disable template editing")));
		ASSERT_THAT(IsFalse(NotEditableValue->HasAnyPropertyFlags(CPF_Edit),
			TEXT("NotEditable should suppress CPF_Edit")));
		ASSERT_THAT(IsTrue(ExpectPropertyFlags(EditConstValue, CPF_Edit | CPF_EditConst),
			TEXT("EditConst should expose an edit-const property surface in this fork")));
		ASSERT_THAT(IsTrue(AdvancedValue->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("AdvancedDisplay should set CPF_AdvancedDisplay")));
		ASSERT_THAT(IsTrue(ConfigValue->HasAnyPropertyFlags(CPF_Config),
			TEXT("Config should set CPF_Config")));
		ASSERT_THAT(IsTrue(SearchableValue->HasAnyPropertyFlags(CPF_AssetRegistrySearchable),
			TEXT("AssetRegistrySearchable should set CPF_AssetRegistrySearchable")));
		ASSERT_THAT(IsTrue(SkipSerializedValue->HasAnyPropertyFlags(CPF_SkipSerialization),
			TEXT("SkipSerialization should set CPF_SkipSerialization")));
		ASSERT_THAT(IsTrue(NoClearActor->HasAnyPropertyFlags(CPF_NoClear),
			TEXT("NoClear should set CPF_NoClear")));
		ASSERT_THAT(IsTrue(TransientValue->HasAnyPropertyFlags(CPF_Transient),
			TEXT("Transient should set CPF_Transient")));
		ASSERT_THAT(IsTrue(SaveGameValue->HasAnyPropertyFlags(CPF_SaveGame),
			TEXT("SaveGame should set CPF_SaveGame")));
		ASSERT_THAT(IsTrue(FixedArray->HasAnyPropertyFlags(CPF_EditFixedSize),
			TEXT("EditFixedSize should set CPF_EditFixedSize")));
		ASSERT_THAT(IsTrue(InlineObject->HasAnyPropertyFlags(CPF_InstancedReference | CPF_ExportObject | CPF_PersistentInstance),
			TEXT("Instanced should mark object properties as instanced/exported persistent references")));
		ASSERT_THAT(IsTrue((MatrixStruct->StructFlags & STRUCT_HasInstancedReference) != 0,
			TEXT("Instanced member inside USTRUCT should mark the generated UScriptStruct as containing instanced references")));
	}

	void UStructEnumTextAndPropertyFlags()
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			UENUM(BlueprintType)
			enum EStructMemberState
			{
				Idle,
				Running,
				Finished
			}

			USTRUCT(BlueprintType)
			struct FStructMemberReflectionData
			{
				UPROPERTY(EditAnywhere)
				EStructMemberState State = EStructMemberState::Idle;

				UPROPERTY(EditAnywhere, BlueprintReadWrite)
				FText Description;

				UPROPERTY(SaveGame)
				int SavedScore = 7;

				UPROPERTY(Transient)
				int RuntimeScratch = 9;
			}

			UCLASS()
			class ACoverageStructMemberReflectionActor : AActor
			{
				UPROPERTY()
				FStructMemberReflectionData Data;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Data.State = EStructMemberState::Finished;
					Data.Description = FText::FromString("Struct text value");
					Data.SavedScore = 42;
					Data.RuntimeScratch = 88;
				}
			}
			)AS");
		UClass* ScriptClass = CompileStructFieldsActorClass(Runtime, TEXT("ASCoverageUStructEnumTextAndFlags.as"), Source, TEXT("ACoverageStructMemberReflectionActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct enum/text member actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FStructProperty* DataProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("Data"));
		ASSERT_THAT(IsNotNull(DataProperty, TEXT("Data should reflect as a struct property")));
		if (DataProperty == nullptr || DataProperty->Struct == nullptr)
		{
			return;
		}

		FEnumProperty* StateProperty = FindFProperty<FEnumProperty>(DataProperty->Struct, TEXT("State"));
		FTextProperty* DescriptionProperty = FindFProperty<FTextProperty>(DataProperty->Struct, TEXT("Description"));
		FIntProperty* SavedScoreProperty = FindFProperty<FIntProperty>(DataProperty->Struct, TEXT("SavedScore"));
		FIntProperty* RuntimeScratchProperty = FindFProperty<FIntProperty>(DataProperty->Struct, TEXT("RuntimeScratch"));
		ASSERT_THAT(IsNotNull(StateProperty, TEXT("Struct enum member should reflect as FEnumProperty")));
		ASSERT_THAT(IsNotNull(DescriptionProperty, TEXT("Struct FText member should reflect as FTextProperty")));
		ASSERT_THAT(IsNotNull(SavedScoreProperty, TEXT("Struct SaveGame int member should reflect")));
		ASSERT_THAT(IsNotNull(RuntimeScratchProperty, TEXT("Struct Transient int member should reflect")));
		if (StateProperty == nullptr || DescriptionProperty == nullptr
			|| SavedScoreProperty == nullptr || RuntimeScratchProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(SavedScoreProperty->HasAnyPropertyFlags(CPF_SaveGame),
			TEXT("SaveGame on a USTRUCT member should set CPF_SaveGame")));
		ASSERT_THAT(IsTrue(RuntimeScratchProperty->HasAnyPropertyFlags(CPF_Transient),
			TEXT("Transient on a USTRUCT member should set CPF_Transient")));
		ASSERT_THAT(IsTrue(DescriptionProperty->HasAnyPropertyFlags(CPF_BlueprintVisible),
			TEXT("BlueprintReadWrite on a USTRUCT FText member should set CPF_BlueprintVisible")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(AActor::StaticClass())));
		AActor* Actor = &Spawner.SpawnActorAt<AActor>(FVector::ZeroVector, FRotator::ZeroRotator, FActorSpawnParameters(), ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UStruct enum/text member actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BeginStructFieldsActorPlay(Runtime, *Actor)));

		void* DataAddress = DataProperty->ContainerPtrToValuePtr<void>(Actor);
		ASSERT_THAT(IsNotNull(DataAddress, TEXT("Actor should store Data struct memory")));
		if (DataAddress == nullptr)
		{
			return;
		}

		const void* StateAddress = StateProperty->ContainerPtrToValuePtr<void>(DataAddress);
		const int64 StateValue = StateProperty->GetUnderlyingProperty()->GetSignedIntPropertyValue(StateAddress);
		ASSERT_THAT(AreEqual(2LL, StateValue, TEXT("Struct enum member should round-trip script assignment")));

		const FText DescriptionValue = DescriptionProperty->GetPropertyValue_InContainer(DataAddress);
		ASSERT_THAT(AreEqual(FString(TEXT("Struct text value")), DescriptionValue.ToString(),
			TEXT("Struct FText member should round-trip script assignment")));
		ASSERT_THAT(AreEqual(42, SavedScoreProperty->GetPropertyValue_InContainer(DataAddress),
			TEXT("SaveGame struct member value should round-trip script assignment")));
		ASSERT_THAT(AreEqual(88, RuntimeScratchProperty->GetPropertyValue_InContainer(DataAddress),
			TEXT("Transient struct member value should round-trip script assignment")));
	}
};

TEST_CASE("AngelscriptBind.Game.UStructFieldsCoverage.UStructPropertySpecifierFlagMatrix", "[Game][UStructFieldsCoverage]")
{
	FBindFixture_RuntimeUStructFieldsCoverageTests_UStructFieldsCoverage_0 FixtureInstance;
	FixtureInstance.UStructPropertySpecifierFlagMatrix();
}
TEST_CASE("AngelscriptBind.Game.UStructFieldsCoverage.UStructEnumTextAndPropertyFlags", "[Game][UStructFieldsCoverage]")
{
	FBindFixture_RuntimeUStructFieldsCoverageTests_UStructFieldsCoverage_0 FixtureInstance;
	FixtureInstance.UStructEnumTextAndPropertyFlags();
}


#endif
