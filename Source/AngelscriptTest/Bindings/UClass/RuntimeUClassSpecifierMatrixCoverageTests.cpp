#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;

TEST_CLASS_WITH_FLAGS(UClassSpecifierMatrixCoverage, "Angelscript.UnitTest.Runtime",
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

	TEST_METHOD(UClassSpecifierCrossProductMatrix)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_SpecifierCrossProductMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(Blueprintable, BlueprintType, Abstract, Transient, Deprecated, NotPlaceable, Config=Game, DefaultConfig, DefaultToInstanced, EditInlineNew, HideDropdown, ClassGroup="CoverageGroup", HideCategories="Rendering", ComponentWrapperClass, meta=(DisplayName="Coverage All Specifiers", ToolTip="All supported specifiers", ShortTooltip="All specifiers", ConversionRoot, HideFunctions="HiddenA,HiddenB", SparseClassDataTypes="SparseData", AutoExpandCategories="Expanded", AutoCollapseCategories="Collapsed", CollapseCategories, DontCollapseCategories, ChildCanTick))
			class ACoverageUClassAllSupportedSpecifiersActor : AActor
			{
				UPROPERTY(Config)
				int ConfigValue = 101;
			}

			UCLASS(NotBlueprintable, BlueprintType, Config=Editor, DefaultToInstanced)
			class UCoverageUClassVariableOnlyConfigObject : UObject
			{
				UPROPERTY(Config)
				int EditorValue = 202;
			}

			UCLASS(Transient, Deprecated, DefaultToInstanced, EditInlineNew, Config=Game, DefaultConfig)
			class UCoverageUClassCombinationBaseObject : UObject
			{
			}

			UCLASS(Blueprintable)
			class UCoverageUClassCombinationChildObject : UCoverageUClassCombinationBaseObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassSpecifierCrossProductMatrix.as"), ScriptSource)));

		UClass* AllSpecifiersClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassAllSupportedSpecifiersActor"));
		UClass* VariableOnlyConfigClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassVariableOnlyConfigObject"));
		UClass* CombinationBaseClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassCombinationBaseObject"));
		UClass* CombinationChildClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassCombinationChildObject"));
		ASSERT_THAT(IsNotNull(AllSpecifiersClass, TEXT("All-supported-specifiers class should be generated")));
		ASSERT_THAT(IsNotNull(VariableOnlyConfigClass, TEXT("Variable-only config class should be generated")));
		ASSERT_THAT(IsNotNull(CombinationBaseClass, TEXT("Combination base class should be generated")));
		ASSERT_THAT(IsNotNull(CombinationChildClass, TEXT("Combination child class should be generated")));
		if (AllSpecifiersClass == nullptr || VariableOnlyConfigClass == nullptr || CombinationBaseClass == nullptr || CombinationChildClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(AllSpecifiersClass->IsChildOf(AActor::StaticClass()), TEXT("All-supported-specifiers class should remain actor-derived")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->HasAnyClassFlags(CLASS_Abstract), TEXT("Abstract should survive the full specifier cross product")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->HasAnyClassFlags(CLASS_Transient), TEXT("Transient should survive the full specifier cross product")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->HasAnyClassFlags(CLASS_Deprecated), TEXT("Deprecated should survive the full specifier cross product")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->HasAnyClassFlags(CLASS_NotPlaceable), TEXT("NotPlaceable should survive the full specifier cross product")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->HasAnyClassFlags(CLASS_Config), TEXT("Config should survive the full specifier cross product")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->HasAnyClassFlags(CLASS_DefaultConfig), TEXT("DefaultConfig should survive the full specifier cross product")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->HasAnyClassFlags(CLASS_DefaultToInstanced), TEXT("DefaultToInstanced should survive the full specifier cross product")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->HasAnyClassFlags(CLASS_EditInlineNew), TEXT("EditInlineNew should survive the full specifier cross product")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->HasAnyClassFlags(CLASS_HideDropDown), TEXT("HideDropdown should survive the full specifier cross product")));
		ASSERT_THAT(AreEqual(FName(TEXT("Game")), AllSpecifiersClass->ClassConfigName, TEXT("Config=Game should survive the full specifier cross product")));

		ASSERT_THAT(AreEqual(FString(TEXT("true")), AllSpecifiersClass->GetMetaData(TEXT("BlueprintType")), TEXT("BlueprintType metadata should survive the full specifier cross product")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), AllSpecifiersClass->GetMetaData(TEXT("Blueprintable")), TEXT("Blueprintable metadata should survive the full specifier cross product")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), AllSpecifiersClass->GetMetaData(TEXT("IsBlueprintBase")), TEXT("Blueprintable should leave the class as a Blueprint base")));
		ASSERT_THAT(AreEqual(FString(TEXT("CoverageGroup")), AllSpecifiersClass->GetMetaData(TEXT("ClassGroupNames")), TEXT("ClassGroup metadata should survive the full specifier cross product")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage All Specifiers")), AllSpecifiersClass->GetMetaData(TEXT("DisplayName")), TEXT("DisplayName metadata should survive the full specifier cross product")));
		ASSERT_THAT(AreEqual(FString(TEXT("All supported specifiers")), AllSpecifiersClass->GetMetaData(TEXT("ToolTip")), TEXT("ToolTip metadata should survive the full specifier cross product")));
		ASSERT_THAT(AreEqual(FString(TEXT("All specifiers")), AllSpecifiersClass->GetMetaData(TEXT("ShortTooltip")), TEXT("ShortTooltip metadata should survive the full specifier cross product")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->GetMetaData(TEXT("HideCategories")).Contains(TEXT("Rendering")), TEXT("HideCategories should preserve explicit categories")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->GetMetaData(TEXT("HideCategories")).Contains(TEXT("DefaultComponents")), TEXT("Actor UCLASS should append DefaultComponents hidden category")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->HasMetaData(TEXT("ComponentWrapperClass")), TEXT("ComponentWrapperClass metadata should survive the full specifier cross product")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->HasMetaData(TEXT("ConversionRoot")), TEXT("ConversionRoot metadata should survive the full specifier cross product")));
		ASSERT_THAT(AreEqual(FString(TEXT("HiddenA,HiddenB")), AllSpecifiersClass->GetMetaData(TEXT("HideFunctions")), TEXT("HideFunctions metadata should survive the full specifier cross product")));
		ASSERT_THAT(AreEqual(FString(TEXT("SparseData")), AllSpecifiersClass->GetMetaData(TEXT("SparseClassDataTypes")), TEXT("SparseClassDataTypes metadata should survive the full specifier cross product")));
		ASSERT_THAT(AreEqual(FString(TEXT("Expanded")), AllSpecifiersClass->GetMetaData(TEXT("AutoExpandCategories")), TEXT("AutoExpandCategories metadata should survive the full specifier cross product")));
		ASSERT_THAT(AreEqual(FString(TEXT("Collapsed")), AllSpecifiersClass->GetMetaData(TEXT("AutoCollapseCategories")), TEXT("AutoCollapseCategories metadata should survive the full specifier cross product")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->HasMetaData(TEXT("CollapseCategories")), TEXT("CollapseCategories metadata should survive the full specifier cross product")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->HasMetaData(TEXT("DontCollapseCategories")), TEXT("DontCollapseCategories metadata should survive the full specifier cross product")));
		ASSERT_THAT(IsTrue(AllSpecifiersClass->HasMetaData(TEXT("ChildCanTick")), TEXT("ChildCanTick metadata should survive the full specifier cross product")));

		FProperty* AllSpecifiersConfigProperty = AllSpecifiersClass->FindPropertyByName(TEXT("ConfigValue"));
		ASSERT_THAT(IsNotNull(AllSpecifiersConfigProperty, TEXT("ConfigValue should be generated on the all-specifiers class")));
		if (AllSpecifiersConfigProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AllSpecifiersConfigProperty->HasAnyPropertyFlags(CPF_Config), TEXT("Config property flag should survive the full specifier cross product")));

		ASSERT_THAT(IsTrue(VariableOnlyConfigClass->HasAnyClassFlags(CLASS_Config), TEXT("Variable-only config class should set CLASS_Config")));
		ASSERT_THAT(IsTrue(VariableOnlyConfigClass->HasAnyClassFlags(CLASS_DefaultToInstanced), TEXT("Variable-only config class should set CLASS_DefaultToInstanced")));
		ASSERT_THAT(IsFalse(VariableOnlyConfigClass->HasAnyClassFlags(CLASS_Abstract), TEXT("Variable-only config class should not inherit unrelated behavior flags")));
		ASSERT_THAT(AreEqual(FName(TEXT("Editor")), VariableOnlyConfigClass->ClassConfigName, TEXT("Config=Editor should set the editor config name")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), VariableOnlyConfigClass->GetMetaData(TEXT("BlueprintType")), TEXT("NotBlueprintable + BlueprintType should keep variable type metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), VariableOnlyConfigClass->GetMetaData(TEXT("NotBlueprintable")), TEXT("NotBlueprintable metadata should be present")));
		ASSERT_THAT(AreEqual(FString(TEXT("false")), VariableOnlyConfigClass->GetMetaData(TEXT("IsBlueprintBase")), TEXT("NotBlueprintable should win over default Blueprint base metadata")));
		ASSERT_THAT(IsFalse(VariableOnlyConfigClass->HasMetaData(TEXT("Blueprintable")), TEXT("NotBlueprintable should remove Blueprintable metadata")));

		ASSERT_THAT(IsTrue(CombinationChildClass->HasAnyClassFlags(CLASS_Config), TEXT("Script child should inherit CLASS_Config from its config parent")));
		ASSERT_THAT(IsTrue(CombinationChildClass->HasAnyClassFlags(CLASS_Transient), TEXT("Script child should inherit CLASS_Transient from its parent")));
		ASSERT_THAT(IsTrue(CombinationChildClass->HasAnyClassFlags(CLASS_Deprecated), TEXT("Script child should inherit CLASS_Deprecated from its parent")));
		ASSERT_THAT(IsTrue(CombinationChildClass->HasAnyClassFlags(CLASS_DefaultToInstanced), TEXT("Script child should inherit CLASS_DefaultToInstanced from its parent")));
		ASSERT_THAT(IsTrue(CombinationChildClass->HasAnyClassFlags(CLASS_DefaultConfig), TEXT("Script child should inherit CLASS_DefaultConfig from its config parent")));
		ASSERT_THAT(IsTrue(CombinationChildClass->HasAnyClassFlags(CLASS_EditInlineNew), TEXT("Script child should inherit CLASS_EditInlineNew from its parent on initial generation")));
		ASSERT_THAT(AreEqual(FName(TEXT("Game")), CombinationChildClass->ClassConfigName, TEXT("Script child should inherit parent config name")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), CombinationChildClass->GetMetaData(TEXT("Blueprintable")), TEXT("Script child should apply its own Blueprintable metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), CombinationChildClass->GetMetaData(TEXT("IsBlueprintBase")), TEXT("Script child Blueprintable should keep it as a Blueprint base")));
	}

	TEST_METHOD(UClassSpecifierOrderAndBoundaryCombinations)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_SpecifierOrderAndBoundaryCombinations"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(Blueprintable, NotBlueprintable, BlueprintType)
			class UCoverageUClassBlueprintOrderNotBaseObject : UObject
			{
			}

			UCLASS(NotBlueprintable, Blueprintable, BlueprintType)
			class UCoverageUClassBlueprintOrderBaseObject : UObject
			{
			}

			UCLASS(DefaultConfig)
			class UCoverageUClassDefaultConfigWithoutConfigObject : UObject
			{
			}

			UCLASS(NotPlaceable, Abstract, Blueprintable)
			class ACoverageUClassAbstractNotPlaceableActor : AActor
			{
			}

			UCLASS(HideCategories="Rendering", meta=(ShowCategories="Rendering", HideCategories="Input", ClassGroupNames="MetaGroup"))
			class ACoverageUClassMetaOverridesActor : AActor
			{
			}

			UCLASS(ClassGroup="FirstGroup", meta=(ClassGroupNames="SecondGroup"))
			class UCoverageUClassClassGroupOverrideObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassSpecifierOrderAndBoundaryCombinations.as"), ScriptSource)));

		UClass* BlueprintOrderNotBaseClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassBlueprintOrderNotBaseObject"));
		UClass* BlueprintOrderBaseClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassBlueprintOrderBaseObject"));
		UClass* DefaultConfigWithoutConfigClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDefaultConfigWithoutConfigObject"));
		UClass* AbstractNotPlaceableClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassAbstractNotPlaceableActor"));
		UClass* MetaOverridesClass = Runtime.CompiledOwner->FindScriptClass(TEXT("ACoverageUClassMetaOverridesActor"));
		UClass* ClassGroupOverrideClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassClassGroupOverrideObject"));
		ASSERT_THAT(IsNotNull(BlueprintOrderNotBaseClass, TEXT("Blueprintable then NotBlueprintable class should be generated")));
		ASSERT_THAT(IsNotNull(BlueprintOrderBaseClass, TEXT("NotBlueprintable then Blueprintable class should be generated")));
		ASSERT_THAT(IsNotNull(DefaultConfigWithoutConfigClass, TEXT("DefaultConfig-without-Config class should be generated")));
		ASSERT_THAT(IsNotNull(AbstractNotPlaceableClass, TEXT("Abstract NotPlaceable actor should be generated")));
		ASSERT_THAT(IsNotNull(MetaOverridesClass, TEXT("Metadata override actor should be generated")));
		ASSERT_THAT(IsNotNull(ClassGroupOverrideClass, TEXT("ClassGroup override class should be generated")));
		if (BlueprintOrderNotBaseClass == nullptr || BlueprintOrderBaseClass == nullptr || DefaultConfigWithoutConfigClass == nullptr
			|| AbstractNotPlaceableClass == nullptr || MetaOverridesClass == nullptr || ClassGroupOverrideClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("true")), BlueprintOrderNotBaseClass->GetMetaData(TEXT("BlueprintType")), TEXT("BlueprintType should survive Blueprintable/NotBlueprintable ordering")));
		ASSERT_THAT(AreEqual(FString(TEXT("false")), BlueprintOrderNotBaseClass->GetMetaData(TEXT("IsBlueprintBase")), TEXT("NotBlueprintable should win when it appears after Blueprintable")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), BlueprintOrderNotBaseClass->GetMetaData(TEXT("NotBlueprintable")), TEXT("NotBlueprintable metadata should remain when it wins ordering")));
		ASSERT_THAT(IsFalse(BlueprintOrderNotBaseClass->HasMetaData(TEXT("Blueprintable")), TEXT("NotBlueprintable should remove Blueprintable metadata when it wins ordering")));

		ASSERT_THAT(AreEqual(FString(TEXT("true")), BlueprintOrderBaseClass->GetMetaData(TEXT("BlueprintType")), TEXT("BlueprintType should survive NotBlueprintable/Blueprintable ordering")));
		ASSERT_THAT(AreEqual(FString(TEXT("false")), BlueprintOrderBaseClass->GetMetaData(TEXT("IsBlueprintBase")), TEXT("NotBlueprintable should win even when Blueprintable appears later")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), BlueprintOrderBaseClass->GetMetaData(TEXT("NotBlueprintable")), TEXT("NotBlueprintable metadata should remain when both Blueprint base specifiers are present")));
		ASSERT_THAT(IsFalse(BlueprintOrderBaseClass->HasMetaData(TEXT("Blueprintable")), TEXT("NotBlueprintable should remove Blueprintable metadata even when Blueprintable appears later")));

		ASSERT_THAT(IsFalse(DefaultConfigWithoutConfigClass->HasAnyClassFlags(CLASS_Config), TEXT("DefaultConfig without Config should not set CLASS_Config")));
		ASSERT_THAT(IsFalse(DefaultConfigWithoutConfigClass->HasAnyClassFlags(CLASS_DefaultConfig), TEXT("DefaultConfig without Config should not set CLASS_DefaultConfig")));
		ASSERT_THAT(IsTrue(DefaultConfigWithoutConfigClass->HasMetaData(TEXT("DefaultConfig")), TEXT("DefaultConfig metadata should still be present when Config is omitted")));

		ASSERT_THAT(IsTrue(AbstractNotPlaceableClass->HasAnyClassFlags(CLASS_Abstract), TEXT("Abstract should combine with NotPlaceable")));
		ASSERT_THAT(IsTrue(AbstractNotPlaceableClass->HasAnyClassFlags(CLASS_NotPlaceable), TEXT("NotPlaceable should combine with Abstract")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), AbstractNotPlaceableClass->GetMetaData(TEXT("Blueprintable")), TEXT("Blueprintable should combine with Abstract and NotPlaceable")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), AbstractNotPlaceableClass->GetMetaData(TEXT("IsBlueprintBase")), TEXT("Abstract NotPlaceable Blueprintable actor should remain a Blueprint base")));

		ASSERT_THAT(IsTrue(MetaOverridesClass->GetMetaData(TEXT("HideCategories")).Contains(TEXT("Input")), TEXT("meta HideCategories should override the top-level HideCategories value before actor defaults append")));
		ASSERT_THAT(IsFalse(MetaOverridesClass->GetMetaData(TEXT("HideCategories")).Contains(TEXT("Rendering")), TEXT("Overridden HideCategories should no longer contain the top-level category")));
		ASSERT_THAT(IsTrue(MetaOverridesClass->GetMetaData(TEXT("HideCategories")).Contains(TEXT("DefaultComponents")), TEXT("Actor metadata override should still receive the DefaultComponents hidden category")));
		ASSERT_THAT(AreEqual(FString(TEXT("Rendering")), MetaOverridesClass->GetMetaData(TEXT("ShowCategories")), TEXT("meta ShowCategories should round-trip when paired with HideCategories")));
		ASSERT_THAT(AreEqual(FString(TEXT("MetaGroup")), MetaOverridesClass->GetMetaData(TEXT("ClassGroupNames")), TEXT("meta ClassGroupNames should round-trip on actors")));
		ASSERT_THAT(AreEqual(FString(TEXT("SecondGroup")), ClassGroupOverrideClass->GetMetaData(TEXT("ClassGroupNames")), TEXT("meta ClassGroupNames should override ClassGroup in the same macro")));
	}

	TEST_METHOD(UClassSpecifierDuplicateOrderingMatrix)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_SpecifierDuplicateOrderingMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(Config=Game, Config=Editor, DefaultConfig)
			class UCoverageUClassConfigLastWinsEditorObject : UObject
			{
				UPROPERTY(Config)
				int EditorConfigValue = 31;
			}

			UCLASS(Config=Editor, Config=Game, DefaultConfig)
			class UCoverageUClassConfigLastWinsGameObject : UObject
			{
				UPROPERTY(Config)
				int GameConfigValue = 37;
			}

			UCLASS(ClassGroup="FirstGroup", ClassGroup="SecondGroup", HideCategories="Rendering", HideCategories="Input", meta=(DisplayName="First Display", DisplayName="Second Display", ShortTooltip="First Short", ShortTooltip="Second Short", ToolTip="First ToolTip", ToolTip="Second ToolTip"))
			class UCoverageUClassDuplicateMetadataObject : UObject
			{
			}

			UCLASS(Blueprintable, NotBlueprintable, Blueprintable, BlueprintType)
			class UCoverageUClassRepeatedBlueprintSpecifiersObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassSpecifierDuplicateOrderingMatrix.as"), ScriptSource)));

		UClass* ConfigLastWinsEditorClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassConfigLastWinsEditorObject"));
		UClass* ConfigLastWinsGameClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassConfigLastWinsGameObject"));
		UClass* DuplicateMetadataClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDuplicateMetadataObject"));
		UClass* RepeatedBlueprintSpecifiersClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassRepeatedBlueprintSpecifiersObject"));
		ASSERT_THAT(IsNotNull(ConfigLastWinsEditorClass, TEXT("Config duplicate ordering class ending in Editor should be generated")));
		ASSERT_THAT(IsNotNull(ConfigLastWinsGameClass, TEXT("Config duplicate ordering class ending in Game should be generated")));
		ASSERT_THAT(IsNotNull(DuplicateMetadataClass, TEXT("Duplicate metadata class should be generated")));
		ASSERT_THAT(IsNotNull(RepeatedBlueprintSpecifiersClass, TEXT("Repeated Blueprint specifier class should be generated")));
		if (ConfigLastWinsEditorClass == nullptr || ConfigLastWinsGameClass == nullptr || DuplicateMetadataClass == nullptr || RepeatedBlueprintSpecifiersClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ConfigLastWinsEditorClass->HasAnyClassFlags(CLASS_Config), TEXT("Repeated Config specifiers should still set CLASS_Config")));
		ASSERT_THAT(IsTrue(ConfigLastWinsEditorClass->HasAnyClassFlags(CLASS_DefaultConfig), TEXT("DefaultConfig should still apply after repeated Config specifiers")));
		ASSERT_THAT(AreEqual(FName(TEXT("Editor")), ConfigLastWinsEditorClass->ClassConfigName, TEXT("Later Config=Editor should override earlier Config=Game")));
		FProperty* EditorConfigValueProperty = ConfigLastWinsEditorClass->FindPropertyByName(TEXT("EditorConfigValue"));
		ASSERT_THAT(IsNotNull(EditorConfigValueProperty, TEXT("EditorConfigValue should be generated")));
		if (EditorConfigValueProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(EditorConfigValueProperty->HasAnyPropertyFlags(CPF_Config), TEXT("Config property should remain config when class config is overwritten")));

		ASSERT_THAT(IsTrue(ConfigLastWinsGameClass->HasAnyClassFlags(CLASS_Config), TEXT("Repeated Config specifiers should set CLASS_Config regardless of order")));
		ASSERT_THAT(IsTrue(ConfigLastWinsGameClass->HasAnyClassFlags(CLASS_DefaultConfig), TEXT("DefaultConfig should apply when repeated Config ends in Game")));
		ASSERT_THAT(AreEqual(FName(TEXT("Game")), ConfigLastWinsGameClass->ClassConfigName, TEXT("Later Config=Game should override earlier Config=Editor")));
		FProperty* GameConfigValueProperty = ConfigLastWinsGameClass->FindPropertyByName(TEXT("GameConfigValue"));
		ASSERT_THAT(IsNotNull(GameConfigValueProperty, TEXT("GameConfigValue should be generated")));
		if (GameConfigValueProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(GameConfigValueProperty->HasAnyPropertyFlags(CPF_Config), TEXT("Config property should remain config when class config order is reversed")));

		ASSERT_THAT(AreEqual(FString(TEXT("SecondGroup")), DuplicateMetadataClass->GetMetaData(TEXT("ClassGroupNames")), TEXT("Later ClassGroup should override earlier ClassGroup")));
		ASSERT_THAT(AreEqual(FString(TEXT("Input")), DuplicateMetadataClass->GetMetaData(TEXT("HideCategories")), TEXT("Later HideCategories should override earlier HideCategories")));
		ASSERT_THAT(AreEqual(FString(TEXT("Second Display")), DuplicateMetadataClass->GetMetaData(TEXT("DisplayName")), TEXT("Later DisplayName metadata should override earlier DisplayName")));
		ASSERT_THAT(AreEqual(FString(TEXT("Second Short")), DuplicateMetadataClass->GetMetaData(TEXT("ShortTooltip")), TEXT("Later ShortTooltip metadata should override earlier ShortTooltip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Second ToolTip")), DuplicateMetadataClass->GetMetaData(TEXT("ToolTip")), TEXT("Later ToolTip metadata should override earlier ToolTip")));

		ASSERT_THAT(AreEqual(FString(TEXT("true")), RepeatedBlueprintSpecifiersClass->GetMetaData(TEXT("BlueprintType")), TEXT("BlueprintType should survive repeated Blueprint base specifiers")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), RepeatedBlueprintSpecifiersClass->GetMetaData(TEXT("NotBlueprintable")), TEXT("NotBlueprintable metadata should remain when repeated with Blueprintable")));
		ASSERT_THAT(AreEqual(FString(TEXT("false")), RepeatedBlueprintSpecifiersClass->GetMetaData(TEXT("IsBlueprintBase")), TEXT("NotBlueprintable should remain the winning Blueprint base state after repeated Blueprintable")));
		ASSERT_THAT(IsFalse(RepeatedBlueprintSpecifiersClass->HasMetaData(TEXT("Blueprintable")), TEXT("NotBlueprintable should suppress Blueprintable metadata after duplicate ordering normalization")));
	}

	TEST_METHOD(UClassSpecifierListSyntaxBoundaryMatrix)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_SpecifierListSyntaxBoundaryMatrix"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(ClassGroup=(ListGroup), HideCategories=(Rendering,Input), DefaultConfig=(Ignored), ComponentWrapperClass=(Ignored), meta=(DisplayName=("List Display"), ShortTooltip=("List Short"), ToolTip=("List ToolTip"), ShowCategories=(Rendering,Input), AutoExpandCategories=(Coverage,Advanced), AutoCollapseCategories=(Collapsed), HideFunctions=(HiddenA,HiddenB), SparseClassDataTypes=(SparseA,SparseB), ConversionRoot=(Ignored), ChildCanTick=(Ignored), CollapseCategories=(Ignored), DontCollapseCategories=(Ignored)))
			class UCoverageUClassListSyntaxObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassSpecifierListSyntaxBoundaryMatrix.as"), ScriptSource)));

		UClass* ListSyntaxClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassListSyntaxObject"));
		ASSERT_THAT(IsNotNull(ListSyntaxClass, TEXT("List-syntax UCLASS boundary class should be generated")));
		if (ListSyntaxClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsFalse(ListSyntaxClass->HasAnyClassFlags(CLASS_DefaultConfig), TEXT("DefaultConfig list syntax without Config should not set CLASS_DefaultConfig")));
		ASSERT_THAT(AreEqual(FString(), ListSyntaxClass->GetMetaData(TEXT("ClassGroupNames")), TEXT("ClassGroup list syntax currently does not serialize list entries into ClassGroupNames")));
		ASSERT_THAT(AreEqual(FString(), ListSyntaxClass->GetMetaData(TEXT("HideCategories")), TEXT("HideCategories list syntax currently does not serialize list entries")));
		ASSERT_THAT(AreEqual(FString(), ListSyntaxClass->GetMetaData(TEXT("DisplayName")), TEXT("DisplayName list syntax currently does not serialize list entries")));
		ASSERT_THAT(AreEqual(FString(), ListSyntaxClass->GetMetaData(TEXT("ShortTooltip")), TEXT("ShortTooltip list syntax currently does not serialize list entries")));
		ASSERT_THAT(AreEqual(FString(), ListSyntaxClass->GetMetaData(TEXT("ToolTip")), TEXT("ToolTip list syntax currently does not serialize list entries")));
		ASSERT_THAT(AreEqual(FString(), ListSyntaxClass->GetMetaData(TEXT("ShowCategories")), TEXT("ShowCategories list syntax currently does not serialize list entries")));
		ASSERT_THAT(AreEqual(FString(), ListSyntaxClass->GetMetaData(TEXT("AutoExpandCategories")), TEXT("AutoExpandCategories list syntax currently does not serialize list entries")));
		ASSERT_THAT(AreEqual(FString(), ListSyntaxClass->GetMetaData(TEXT("AutoCollapseCategories")), TEXT("AutoCollapseCategories list syntax currently does not serialize list entries")));
		ASSERT_THAT(AreEqual(FString(), ListSyntaxClass->GetMetaData(TEXT("HideFunctions")), TEXT("HideFunctions list syntax currently does not serialize list entries")));
		ASSERT_THAT(AreEqual(FString(), ListSyntaxClass->GetMetaData(TEXT("SparseClassDataTypes")), TEXT("SparseClassDataTypes list syntax currently does not serialize list entries")));
	}
};

#endif
