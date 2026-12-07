#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;

TEST_CLASS_WITH_FLAGS(UStructMetadataCoverage, "Angelscript.UnitTest.Runtime",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
	static UClass* CompileStructMetadataActorClass(FRuntimeLiteralFixture& Runtime, const TCHAR* File, const FString& Source, const TCHAR* Name)
	{
		FCompileObservation Observation;
		const FName ModuleName(*FPaths::GetBaseFilename(File));
		return Runtime.Compile(ModuleName, File, Source, Observation) ? Runtime.CompiledOwner->FindScriptClass(Name) : nullptr;
	}

	using FScriptFloatProperty = FDoubleProperty;


	TEST_METHOD(UStructNestedDefaultsReflection)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FNestedDefaultLeaf
			{
				UPROPERTY(EditAnywhere)
				int Count = 17;

				UPROPERTY(BlueprintReadOnly)
				FString Label = "LeafDefault";
			}

			USTRUCT(BlueprintType)
			struct FNestedDefaultBranch
			{
				UPROPERTY(EditAnywhere)
				int Weight = 29;

				UPROPERTY(EditAnywhere)
				FNestedDefaultLeaf Leaf;
			}

			UCLASS()
			class ACoverageStructNestedDefaultsActor : AActor
			{
				UPROPERTY(EditAnywhere)
				FNestedDefaultBranch Defaults;
			}
			)AS");
		UClass* ScriptClass = CompileStructMetadataActorClass(Runtime, TEXT("ASCoverageUStructNestedDefaultsReflection.as"), Source, TEXT("ACoverageStructNestedDefaultsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct nested-defaults actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UObject* ClassDefaultObject = ScriptClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(ClassDefaultObject, TEXT("UStruct nested-defaults actor should expose a CDO")));
		if (ClassDefaultObject == nullptr)
		{
			return;
		}

		FStructProperty* DefaultsProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("Defaults"));
		ASSERT_THAT(IsNotNull(DefaultsProperty, TEXT("Defaults should be reflected as an outer struct property")));
		if (DefaultsProperty == nullptr)
		{
			return;
		}

		UScriptStruct* BranchStruct = DefaultsProperty->Struct;
		ASSERT_THAT(IsNotNull(BranchStruct, TEXT("Defaults should have a generated branch UScriptStruct")));
		if (BranchStruct == nullptr)
		{
			return;
		}

		FIntProperty* WeightProperty = FindFProperty<FIntProperty>(BranchStruct, TEXT("Weight"));
		FStructProperty* LeafProperty = FindFProperty<FStructProperty>(BranchStruct, TEXT("Leaf"));
		ASSERT_THAT(IsNotNull(WeightProperty, TEXT("Nested branch should reflect Weight")));
		if (WeightProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsNotNull(LeafProperty, TEXT("Nested branch should reflect Leaf")));
		if (LeafProperty == nullptr)
		{
			return;
		}

		UScriptStruct* LeafStruct = LeafProperty->Struct;
		ASSERT_THAT(IsNotNull(LeafStruct, TEXT("Leaf should have a generated leaf UScriptStruct")));
		if (LeafStruct == nullptr)
		{
			return;
		}

		FIntProperty* CountProperty = FindFProperty<FIntProperty>(LeafStruct, TEXT("Count"));
		FStrProperty* LabelProperty = FindFProperty<FStrProperty>(LeafStruct, TEXT("Label"));
		ASSERT_THAT(IsNotNull(CountProperty, TEXT("Nested leaf should reflect Count")));
		if (CountProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsNotNull(LabelProperty, TEXT("Nested leaf should reflect Label")));
		if (LabelProperty == nullptr)
		{
			return;
		}

		void* DefaultsAddress = DefaultsProperty->ContainerPtrToValuePtr<void>(ClassDefaultObject);
		ASSERT_THAT(IsNotNull(DefaultsAddress, TEXT("CDO should store Defaults struct memory")));
		if (DefaultsAddress == nullptr)
		{
			return;
		}

		void* LeafAddress = LeafProperty->ContainerPtrToValuePtr<void>(DefaultsAddress);
		ASSERT_THAT(IsNotNull(LeafAddress, TEXT("CDO should store nested Leaf struct memory")));
		if (LeafAddress == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(29, WeightProperty->GetPropertyValue_InContainer(DefaultsAddress),
			TEXT("Nested branch int default should propagate to the CDO")));
		ASSERT_THAT(AreEqual(17, CountProperty->GetPropertyValue_InContainer(LeafAddress),
			TEXT("Nested leaf int default should propagate to the CDO")));
		ASSERT_THAT(AreEqual(FString(TEXT("LeafDefault")), LabelProperty->GetPropertyValue_InContainer(LeafAddress),
			TEXT("Nested leaf FString default should propagate to the CDO")));
	}

	TEST_METHOD(UStructMetadataAliasAndDeprecationMatrix)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FStructMetadataAliasCarrier
			{
				UPROPERTY(EditAnywhere, meta=(ScriptName="AliasCount"))
				int NativeCount = 4;

				UPROPERTY(EditAnywhere, meta=(DeprecatedProperty, DeprecationMessage="Use NativeCount instead"))
				int DeprecatedCount = 9;

				UPROPERTY(EditAnywhere, meta=(ScriptName="AliasLabel", DeprecatedProperty, DeprecationMessage="Use AliasLabel instead"))
				FString NativeLabel = "AliasDefault";
			}

			UCLASS()
			class ACoverageStructMetadataAliasActor : AActor
			{
				UPROPERTY()
				FStructMetadataAliasCarrier Data;
			}
			)AS");
		UClass* ScriptClass = CompileStructMetadataActorClass(Runtime, TEXT("ASCoverageUStructMetadataAliasAndDeprecation.as"), Source, TEXT("ACoverageStructMetadataAliasActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct metadata alias/deprecation actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FStructProperty* DataProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("Data"));
		ASSERT_THAT(IsNotNull(DataProperty, TEXT("Data property should expose the alias/deprecation metadata struct")));
		if (DataProperty == nullptr || DataProperty->Struct == nullptr)
		{
			return;
		}

		UScriptStruct* MetadataStruct = DataProperty->Struct;
		FIntProperty* NativeCountProperty = FindFProperty<FIntProperty>(MetadataStruct, TEXT("NativeCount"));
		FIntProperty* DeprecatedCountProperty = FindFProperty<FIntProperty>(MetadataStruct, TEXT("DeprecatedCount"));
		FStrProperty* NativeLabelProperty = FindFProperty<FStrProperty>(MetadataStruct, TEXT("NativeLabel"));
		ASSERT_THAT(IsNotNull(NativeCountProperty, TEXT("ScriptName metadata member should keep its reflected native property name")));
		ASSERT_THAT(IsNotNull(DeprecatedCountProperty, TEXT("DeprecatedProperty metadata member should keep its reflected native property name")));
		ASSERT_THAT(IsNotNull(NativeLabelProperty, TEXT("Combined alias/deprecated member should keep its reflected native property name")));
		if (NativeCountProperty == nullptr || DeprecatedCountProperty == nullptr || NativeLabelProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("AliasCount")), NativeCountProperty->GetMetaData(TEXT("ScriptName")),
			TEXT("USTRUCT int member ScriptName metadata should round-trip as opaque metadata")));
		ASSERT_THAT(IsNull(FindFProperty<FProperty>(MetadataStruct, TEXT("AliasCount")),
			TEXT("USTRUCT property ScriptName metadata must be ignored and must not create a renamed property")));
		ASSERT_THAT(IsFalse(NativeCountProperty->HasMetaData(TEXT("DeprecatedProperty")),
			TEXT("USTRUCT ScriptName-only member should not gain DeprecatedProperty metadata")));
		ASSERT_THAT(IsTrue(DeprecatedCountProperty->HasMetaData(TEXT("DeprecatedProperty")),
			TEXT("USTRUCT int member DeprecatedProperty metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Use NativeCount instead")), DeprecatedCountProperty->GetMetaData(TEXT("DeprecationMessage")),
			TEXT("USTRUCT int member DeprecationMessage metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("AliasLabel")), NativeLabelProperty->GetMetaData(TEXT("ScriptName")),
			TEXT("USTRUCT FString member ScriptName metadata should round-trip as opaque metadata")));
		ASSERT_THAT(IsNull(FindFProperty<FProperty>(MetadataStruct, TEXT("AliasLabel")),
			TEXT("USTRUCT property ScriptName metadata must be ignored and must not create a renamed property")));
		ASSERT_THAT(IsTrue(NativeLabelProperty->HasMetaData(TEXT("DeprecatedProperty")),
			TEXT("USTRUCT member should support ScriptName and DeprecatedProperty metadata together")));
		ASSERT_THAT(AreEqual(FString(TEXT("Use AliasLabel instead")), NativeLabelProperty->GetMetaData(TEXT("DeprecationMessage")),
			TEXT("USTRUCT combined member DeprecationMessage metadata should round-trip")));

		UObject* DefaultObject = ScriptClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(DefaultObject, TEXT("Alias/deprecation metadata actor CDO should exist")));
		if (DefaultObject == nullptr)
		{
			return;
		}

		void* DataAddress = DataProperty->ContainerPtrToValuePtr<void>(DefaultObject);
		ASSERT_THAT(IsNotNull(DataAddress, TEXT("Alias/deprecation metadata CDO should store nested struct memory")));
		if (DataAddress == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(4, NativeCountProperty->GetPropertyValue_InContainer(DataAddress),
			TEXT("ScriptName metadata should not disturb USTRUCT int member defaults")));
		ASSERT_THAT(AreEqual(9, DeprecatedCountProperty->GetPropertyValue_InContainer(DataAddress),
			TEXT("DeprecatedProperty metadata should not disturb USTRUCT int member defaults")));
		ASSERT_THAT(AreEqual(FString(TEXT("AliasDefault")), NativeLabelProperty->GetPropertyValue_InContainer(DataAddress),
			TEXT("Combined alias/deprecation metadata should not disturb USTRUCT FString member defaults")));
	}

	TEST_METHOD(UStructAdvancedMetadata)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		const FString Source = TEXT(R"AS(
			USTRUCT(meta=(DisplayName="Coverage Metadata Struct", ToolTip="Struct tooltip text", ShortToolTip="Struct short tooltip", CoverageStructKey="StructValue"))
			struct FStructMetadataCarrier
			{
				UPROPERTY(EditAnywhere, Category="Coverage|StructMeta", meta=(DisplayName="Count Value", ToolTip="Count tooltip text", ShortToolTip="Count short tooltip", CoveragePropertyKey="CountValue", ClampMin="1", ClampMax="9"))
				int Count = 3;

				UPROPERTY(EditAnywhere, Category="Coverage|StructMeta", meta=(DisplayName="Ratio Value", UIMin="0.0", UIMax="1.0", Units="Percent"))
				float Ratio = 0.5;

				UPROPERTY(EditAnywhere, Category="Coverage|StructMeta", meta=(ClampMin="-180.0", ClampMax="180.0", UIMin="-90.0", UIMax="90.0", Units="Degrees"))
				float Angle = 15.0;

				UPROPERTY(BlueprintReadOnly, meta=(DisplayName="Label Value", ToolTip="Label tooltip text"))
				FString Label = "Initial";
			}

			UCLASS()
			class ACoverageStructMetadataActor : AActor
			{
				UPROPERTY()
				FStructMetadataCarrier Data;
			}
			)AS");
		UClass* ScriptClass = CompileStructMetadataActorClass(Runtime, TEXT("ASCoverageUStructAdvancedMetadata.as"), Source, TEXT("ACoverageStructMetadataActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UStruct advanced metadata actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FStructProperty* DataProperty = FindFProperty<FStructProperty>(ScriptClass, TEXT("Data"));
		ASSERT_THAT(IsNotNull(DataProperty, TEXT("Data property should expose the generated metadata struct")));
		if (DataProperty == nullptr)
		{
			return;
		}

		UScriptStruct* MetadataStruct = DataProperty->Struct;
		ASSERT_THAT(IsNotNull(MetadataStruct, TEXT("Generated metadata struct should have a backing UScriptStruct")));
		if (MetadataStruct == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("Coverage Metadata Struct")), MetadataStruct->GetMetaData(TEXT("DisplayName")),
			TEXT("USTRUCT DisplayName metadata should round-trip to UScriptStruct")));
		ASSERT_THAT(AreEqual(FString(TEXT("Struct tooltip text")), MetadataStruct->GetMetaData(TEXT("ToolTip")),
			TEXT("USTRUCT ToolTip metadata should round-trip to UScriptStruct")));
		ASSERT_THAT(AreEqual(FString(TEXT("Struct short tooltip")), MetadataStruct->GetMetaData(TEXT("ShortToolTip")),
			TEXT("USTRUCT ShortToolTip metadata should round-trip to UScriptStruct")));
		ASSERT_THAT(AreEqual(FString(TEXT("StructValue")), MetadataStruct->GetMetaData(TEXT("CoverageStructKey")),
			TEXT("USTRUCT custom metadata should round-trip to UScriptStruct")));

		FIntProperty* CountProperty = FindFProperty<FIntProperty>(MetadataStruct, TEXT("Count"));
		ASSERT_THAT(IsNotNull(CountProperty, TEXT("Count member should exist on generated UScriptStruct")));
		if (CountProperty == nullptr)
		{
			return;
		}

		FStrProperty* LabelProperty = FindFProperty<FStrProperty>(MetadataStruct, TEXT("Label"));
		ASSERT_THAT(IsNotNull(LabelProperty, TEXT("Label member should exist on generated UScriptStruct")));
		if (LabelProperty == nullptr)
		{
			return;
		}

		FScriptFloatProperty* RatioProperty = FindFProperty<FScriptFloatProperty>(MetadataStruct, TEXT("Ratio"));
		ASSERT_THAT(IsNotNull(RatioProperty, TEXT("Ratio member should exist on generated UScriptStruct")));
		if (RatioProperty == nullptr)
		{
			return;
		}

		FScriptFloatProperty* AngleProperty = FindFProperty<FScriptFloatProperty>(MetadataStruct, TEXT("Angle"));
		ASSERT_THAT(IsNotNull(AngleProperty, TEXT("Angle member should exist on generated UScriptStruct")));
		if (AngleProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|StructMeta")), CountProperty->GetMetaData(TEXT("Category")),
			TEXT("USTRUCT member Category metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Count Value")), CountProperty->GetMetaData(TEXT("DisplayName")),
			TEXT("USTRUCT int member DisplayName metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Count tooltip text")), CountProperty->GetMetaData(TEXT("ToolTip")),
			TEXT("USTRUCT int member ToolTip metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Count short tooltip")), CountProperty->GetMetaData(TEXT("ShortToolTip")),
			TEXT("USTRUCT int member ShortToolTip metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("CountValue")), CountProperty->GetMetaData(TEXT("CoveragePropertyKey")),
			TEXT("USTRUCT int member custom metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("1")), CountProperty->GetMetaData(TEXT("ClampMin")),
			TEXT("USTRUCT int member ClampMin metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("9")), CountProperty->GetMetaData(TEXT("ClampMax")),
			TEXT("USTRUCT int member ClampMax metadata should round-trip")));

		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|StructMeta")), RatioProperty->GetMetaData(TEXT("Category")),
			TEXT("USTRUCT float member Category metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Ratio Value")), RatioProperty->GetMetaData(TEXT("DisplayName")),
			TEXT("USTRUCT float member DisplayName metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("0.0")), RatioProperty->GetMetaData(TEXT("UIMin")),
			TEXT("USTRUCT float member UIMin metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("1.0")), RatioProperty->GetMetaData(TEXT("UIMax")),
			TEXT("USTRUCT float member UIMax metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Percent")), RatioProperty->GetMetaData(TEXT("Units")),
			TEXT("USTRUCT float member Units metadata should round-trip")));

		ASSERT_THAT(AreEqual(FString(TEXT("-180.0")), AngleProperty->GetMetaData(TEXT("ClampMin")),
			TEXT("USTRUCT float member ClampMin metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("180.0")), AngleProperty->GetMetaData(TEXT("ClampMax")),
			TEXT("USTRUCT float member ClampMax metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("-90.0")), AngleProperty->GetMetaData(TEXT("UIMin")),
			TEXT("USTRUCT float member combined UIMin metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("90.0")), AngleProperty->GetMetaData(TEXT("UIMax")),
			TEXT("USTRUCT float member combined UIMax metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Degrees")), AngleProperty->GetMetaData(TEXT("Units")),
			TEXT("USTRUCT float member combined Units metadata should round-trip")));

		ASSERT_THAT(AreEqual(FString(TEXT("Label Value")), LabelProperty->GetMetaData(TEXT("DisplayName")),
			TEXT("USTRUCT FString member DisplayName metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Label tooltip text")), LabelProperty->GetMetaData(TEXT("ToolTip")),
			TEXT("USTRUCT FString member ToolTip metadata should round-trip")));
	}
};

#endif
