#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;

TEST_CLASS_WITH_FLAGS(UClassMetadataCoverage, "Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
    static bool CompileUClassFixture(FAutomationTestBase& Test, FRuntimeLiteralFixture& Runtime,
        FName OriginalModuleName, const FString& Filename, const FString& ScriptSource)
    {
        FCompileObservation Observation;
        const FName ActualModuleName(*FPaths::GetBaseFilename(Filename));
        const bool bCompiled = Runtime.Compile(ActualModuleName, Filename, ScriptSource, Observation);
        return Test.TestTrue(*FString::Printf(TEXT("UCLASS coverage module '%s' should compile"), *OriginalModuleName.ToString()), bCompiled);
    }

	TEST_METHOD(UClassBlueprintAndAbstractSpecifiers)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_BlueprintAndAbstractSpecifiers"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(Blueprintable, Abstract)
			class ACoverageUClassAbstractBlueprintableActor : AActor
			{
			}

			UCLASS(NotBlueprintable, BlueprintType)
			class UCoverageUClassBlueprintVariableOnlyObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassBlueprintAndAbstractSpecifiers.as"), ScriptSource)));

		UClass* AbstractBlueprintableClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassAbstractBlueprintableActor"));
		UClass* BlueprintVariableOnlyClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassBlueprintVariableOnlyObject"));
		ASSERT_THAT(IsNotNull(AbstractBlueprintableClass, TEXT("Blueprintable Abstract class should be generated")));
		ASSERT_THAT(IsNotNull(BlueprintVariableOnlyClass, TEXT("NotBlueprintable BlueprintType class should be generated")));
		if (AbstractBlueprintableClass == nullptr || BlueprintVariableOnlyClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(AbstractBlueprintableClass->HasAnyClassFlags(CLASS_Abstract), TEXT("Abstract should set CLASS_Abstract")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), AbstractBlueprintableClass->GetMetaData(TEXT("Blueprintable")), TEXT("Blueprintable metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), AbstractBlueprintableClass->GetMetaData(TEXT("BlueprintType")), TEXT("Generated non-statics classes should remain BlueprintType")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), AbstractBlueprintableClass->GetMetaData(TEXT("IsBlueprintBase")), TEXT("Blueprintable Abstract class should remain a Blueprint base")));

		ASSERT_THAT(AreEqual(FString(TEXT("true")), BlueprintVariableOnlyClass->GetMetaData(TEXT("BlueprintType")), TEXT("BlueprintType metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), BlueprintVariableOnlyClass->GetMetaData(TEXT("NotBlueprintable")), TEXT("NotBlueprintable metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("false")), BlueprintVariableOnlyClass->GetMetaData(TEXT("IsBlueprintBase")), TEXT("NotBlueprintable should clear Blueprint base metadata")));
	}

	TEST_METHOD(UClassConfigAndInlineCreationSpecifiers)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_ConfigAndInlineCreationSpecifiers"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(Config=Game, DefaultConfig, DefaultToInstanced, EditInlineNew, HideDropdown)
			class UCoverageUClassConfigInlineObject : UObject
			{
				UPROPERTY(Config)
				int ConfigValue = 7;
			}

			UCLASS(Config=Editor)
			class UCoverageUClassEditorConfigObject : UObject
			{
				UPROPERTY(Config)
				int EditorValue = 11;
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassConfigAndInlineCreationSpecifiers.as"), ScriptSource)));

		UClass* ConfigInlineClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassConfigInlineObject"));
		UClass* EditorConfigClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassEditorConfigObject"));
		ASSERT_THAT(IsNotNull(ConfigInlineClass, TEXT("Config inline object class should be generated")));
		ASSERT_THAT(IsNotNull(EditorConfigClass, TEXT("Editor config object class should be generated")));
		if (ConfigInlineClass == nullptr || EditorConfigClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ConfigInlineClass->HasAnyClassFlags(CLASS_Config), TEXT("Config=Game should set CLASS_Config")));
		ASSERT_THAT(IsTrue(ConfigInlineClass->HasAnyClassFlags(CLASS_DefaultConfig), TEXT("DefaultConfig should set CLASS_DefaultConfig on config classes")));
		ASSERT_THAT(IsTrue(ConfigInlineClass->HasAnyClassFlags(CLASS_DefaultToInstanced), TEXT("DefaultToInstanced should set CLASS_DefaultToInstanced")));
		ASSERT_THAT(IsTrue(ConfigInlineClass->HasAnyClassFlags(CLASS_EditInlineNew), TEXT("EditInlineNew should set CLASS_EditInlineNew")));
		ASSERT_THAT(IsTrue(ConfigInlineClass->HasAnyClassFlags(CLASS_HideDropDown), TEXT("HideDropdown should set CLASS_HideDropDown")));
		ASSERT_THAT(AreEqual(FName(TEXT("Game")), ConfigInlineClass->ClassConfigName, TEXT("Config=Game should set ClassConfigName")));

		FProperty* ConfigValueProperty = ConfigInlineClass->FindPropertyByName(TEXT("ConfigValue"));
		ASSERT_THAT(IsNotNull(ConfigValueProperty, TEXT("ConfigValue property should be generated")));
		if (ConfigValueProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ConfigValueProperty->HasAnyPropertyFlags(CPF_Config), TEXT("UPROPERTY(Config) should set CPF_Config")));

		ASSERT_THAT(IsTrue(EditorConfigClass->HasAnyClassFlags(CLASS_Config), TEXT("Config=Editor should set CLASS_Config")));
		ASSERT_THAT(AreEqual(FName(TEXT("Editor")), EditorConfigClass->ClassConfigName, TEXT("Config=Editor should set ClassConfigName")));
	}

	TEST_METHOD(UClassDisplayAndCategoryMetadata)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_DisplayAndCategoryMetadata"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(ClassGroup="Coverage", HideCategories="Rendering", meta=(DisplayName="Coverage Metadata Object", ToolTip="Full class tooltip", ShortTooltip="Short class tooltip", IsBlueprintBase="true", ChildCanTick, IgnoreCategoryKeywordsInSubclasses))
			class UCoverageUClassDisplayMetadataObject : UObject
			{
			}

			UCLASS(HideCategories="Rendering")
			class UCoverageUClassHiddenCategoryBaseObject : UObject
			{
			}

			UCLASS(HideCategories="Rendering", meta=(ShowCategories="Rendering", AutoExpandCategories="Coverage", AutoCollapseCategories="Advanced"))
			class UCoverageUClassShownCategoryObject : UCoverageUClassHiddenCategoryBaseObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassDisplayAndCategoryMetadata.as"), ScriptSource)));

		UClass* DisplayMetadataClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDisplayMetadataObject"));
		UClass* HiddenCategoryClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassHiddenCategoryBaseObject"));
		UClass* ShownCategoryClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassShownCategoryObject"));
		ASSERT_THAT(IsNotNull(DisplayMetadataClass, TEXT("Display metadata class should be generated")));
		ASSERT_THAT(IsNotNull(HiddenCategoryClass, TEXT("Hidden category class should be generated")));
		ASSERT_THAT(IsNotNull(ShownCategoryClass, TEXT("Shown category class should be generated")));
		if (DisplayMetadataClass == nullptr || HiddenCategoryClass == nullptr || ShownCategoryClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("Coverage")), DisplayMetadataClass->GetMetaData(TEXT("ClassGroupNames")), TEXT("ClassGroup should emit ClassGroupNames metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Rendering")), DisplayMetadataClass->GetMetaData(TEXT("HideCategories")), TEXT("HideCategories should emit metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage Metadata Object")), DisplayMetadataClass->GetMetaData(TEXT("DisplayName")), TEXT("DisplayName metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Full class tooltip")), DisplayMetadataClass->GetMetaData(TEXT("ToolTip")), TEXT("ToolTip metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Short class tooltip")), DisplayMetadataClass->GetMetaData(TEXT("ShortTooltip")), TEXT("ShortTooltip metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), DisplayMetadataClass->GetMetaData(TEXT("IsBlueprintBase")), TEXT("IsBlueprintBase metadata should round-trip")));
		ASSERT_THAT(IsTrue(DisplayMetadataClass->HasMetaData(TEXT("ChildCanTick")), TEXT("ChildCanTick metadata should be present")));
		ASSERT_THAT(IsTrue(DisplayMetadataClass->HasMetaData(TEXT("IgnoreCategoryKeywordsInSubclasses")), TEXT("IgnoreCategoryKeywordsInSubclasses metadata should be present")));

		ASSERT_THAT(AreEqual(FString(TEXT("Rendering")), HiddenCategoryClass->GetMetaData(TEXT("HideCategories")), TEXT("Base HideCategories metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Rendering")), ShownCategoryClass->GetMetaData(TEXT("ShowCategories")), TEXT("ShowCategories metadata should round-trip through meta")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage")), ShownCategoryClass->GetMetaData(TEXT("AutoExpandCategories")), TEXT("AutoExpandCategories metadata should round-trip through meta")));
		ASSERT_THAT(AreEqual(FString(TEXT("Advanced")), ShownCategoryClass->GetMetaData(TEXT("AutoCollapseCategories")), TEXT("AutoCollapseCategories metadata should round-trip through meta")));
	}

	TEST_METHOD(UClassBehaviorFlags)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_BehaviorFlags"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(Transient, Deprecated)
			class UCoverageUClassTransientDeprecatedObject : UObject
			{
			}

			UCLASS(NotPlaceable)
			class ACoverageUClassNotPlaceableActor : AActor
			{
			}

			UCLASS()
			class ACoverageUClassDefaultPlaceableActor : AActor
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassBehaviorFlags.as"), ScriptSource)));

		UClass* TransientDeprecatedClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassTransientDeprecatedObject"));
		UClass* NotPlaceableActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassNotPlaceableActor"));
		UClass* DefaultPlaceableActorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassDefaultPlaceableActor"));
		ASSERT_THAT(IsNotNull(TransientDeprecatedClass, TEXT("Transient Deprecated class should be generated")));
		ASSERT_THAT(IsNotNull(NotPlaceableActorClass, TEXT("NotPlaceable actor class should be generated")));
		ASSERT_THAT(IsNotNull(DefaultPlaceableActorClass, TEXT("Default placeable actor class should be generated")));
		if (TransientDeprecatedClass == nullptr || NotPlaceableActorClass == nullptr || DefaultPlaceableActorClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(TransientDeprecatedClass->HasAnyClassFlags(CLASS_Transient), TEXT("Transient should set CLASS_Transient")));
		ASSERT_THAT(IsTrue(TransientDeprecatedClass->HasAnyClassFlags(CLASS_Deprecated), TEXT("Deprecated should set CLASS_Deprecated")));
		ASSERT_THAT(IsTrue(NotPlaceableActorClass->HasAnyClassFlags(CLASS_NotPlaceable), TEXT("NotPlaceable should set CLASS_NotPlaceable")));
		ASSERT_THAT(IsFalse(DefaultPlaceableActorClass->HasAnyClassFlags(CLASS_NotPlaceable), TEXT("Actor classes should be placeable by default")));
	}

	TEST_METHOD(UClassSpecialAndInheritedMetadata)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_SpecialAndInheritedMetadata"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(ComponentWrapperClass, meta=(ConversionRoot, HideFunctions="CoverageHiddenFunction", SparseClassDataTypes="CoverageSparseData", AutoExpandCategories="CoverageExpanded", CollapseCategories, DontCollapseCategories))
			class UCoverageUClassSpecialMetadataBaseObject : UObject
			{
			}

			UCLASS()
			class UCoverageUClassInheritedMetadataObject : UCoverageUClassSpecialMetadataBaseObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassSpecialAndInheritedMetadata.as"), ScriptSource)));

		UClass* SpecialMetadataClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassSpecialMetadataBaseObject"));
		UClass* InheritedMetadataClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassInheritedMetadataObject"));
		ASSERT_THAT(IsNotNull(SpecialMetadataClass, TEXT("Special metadata class should be generated")));
		ASSERT_THAT(IsNotNull(InheritedMetadataClass, TEXT("Inherited metadata class should be generated")));
		if (SpecialMetadataClass == nullptr || InheritedMetadataClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(SpecialMetadataClass->HasMetaData(TEXT("ComponentWrapperClass")), TEXT("ComponentWrapperClass should emit metadata")));
		ASSERT_THAT(IsTrue(SpecialMetadataClass->HasMetaData(TEXT("ConversionRoot")), TEXT("ConversionRoot metadata should be present")));
		ASSERT_THAT(AreEqual(FString(TEXT("CoverageHiddenFunction")), SpecialMetadataClass->GetMetaData(TEXT("HideFunctions")), TEXT("HideFunctions metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("CoverageSparseData")), SpecialMetadataClass->GetMetaData(TEXT("SparseClassDataTypes")), TEXT("SparseClassDataTypes metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("CoverageExpanded")), SpecialMetadataClass->GetMetaData(TEXT("AutoExpandCategories")), TEXT("AutoExpandCategories metadata should round-trip")));
		ASSERT_THAT(IsTrue(SpecialMetadataClass->HasMetaData(TEXT("CollapseCategories")), TEXT("CollapseCategories metadata should be present")));
		ASSERT_THAT(IsTrue(SpecialMetadataClass->HasMetaData(TEXT("DontCollapseCategories")), TEXT("DontCollapseCategories metadata should be present")));

		ASSERT_THAT(AreEqual(FString(TEXT("CoverageHiddenFunction")), InheritedMetadataClass->GetMetaData(TEXT("HideFunctions")), TEXT("HideFunctions should be copied to subclasses")));
		ASSERT_THAT(AreEqual(FString(TEXT("CoverageSparseData")), InheritedMetadataClass->GetMetaData(TEXT("SparseClassDataTypes")), TEXT("SparseClassDataTypes should be copied to subclasses")));
		ASSERT_THAT(AreEqual(FString(TEXT("CoverageExpanded")), InheritedMetadataClass->GetMetaData(TEXT("AutoExpandCategories")), TEXT("AutoExpandCategories should be copied to subclasses")));
	}
};

#endif
