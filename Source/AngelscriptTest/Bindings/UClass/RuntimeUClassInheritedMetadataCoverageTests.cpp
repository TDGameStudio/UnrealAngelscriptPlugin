#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;

TEST_CLASS_WITH_FLAGS(UClassInheritedMetadataCoverage, "Angelscript.UnitTest.Runtime",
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

	TEST_METHOD(UClassScriptOnlyAndDisplayNameMetadata)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_ScriptOnlyAndDisplayNameMetadata"));

		const FString ScriptSource = TEXT(R"AS(
			class FCoverageUClassPlainScriptState
			{
				int Value = 5;
			}

			UCLASS()
			class UCoverageUClassDefaultDisplayNameObject : UObject
			{
			}

			UCLASS(meta=(DisplayName="Coverage Explicit Display Object"))
			class UCoverageUClassExplicitDisplayNameObject : UObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassScriptOnlyAndDisplayNameMetadata.as"), ScriptSource)));

		UClass* PlainScriptClass = Runtime.CompiledOwner->FindScriptClass(TEXT("FCoverageUClassPlainScriptState"));
		UClass* DefaultDisplayNameClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDefaultDisplayNameObject"));
		UClass* ExplicitDisplayNameClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassExplicitDisplayNameObject"));
		ASSERT_THAT(IsNotNull(PlainScriptClass, TEXT("Script-only classes without UCLASS should still publish a script UClass in this fork")));
		ASSERT_THAT(IsNotNull(DefaultDisplayNameClass, TEXT("Default display-name UCLASS should be generated")));
		ASSERT_THAT(IsNotNull(ExplicitDisplayNameClass, TEXT("Explicit display-name UCLASS should be generated")));
		if (PlainScriptClass == nullptr || DefaultDisplayNameClass == nullptr || ExplicitDisplayNameClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(PlainScriptClass->HasMetaData(TEXT("DisplayName")), TEXT("Script-only classes receive generated fallback DisplayName metadata in this fork")));
		ASSERT_THAT(IsFalse(PlainScriptClass->GetMetaData(TEXT("DisplayName")).IsEmpty(), TEXT("Script-only fallback DisplayName metadata should not be empty")));
		ASSERT_THAT(IsTrue(DefaultDisplayNameClass->HasMetaData(TEXT("DisplayName")), TEXT("Generated UCLASS should receive fallback DisplayName metadata")));
		ASSERT_THAT(IsFalse(DefaultDisplayNameClass->GetMetaData(TEXT("DisplayName")).IsEmpty(), TEXT("Fallback DisplayName metadata should not be empty")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage Explicit Display Object")), ExplicitDisplayNameClass->GetMetaData(TEXT("DisplayName")), TEXT("Explicit DisplayName metadata should override fallback generation")));
	}

	TEST_METHOD(UClassInheritedFlagsAndConfig)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_InheritedFlagsAndConfig"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(Transient, Deprecated, DefaultToInstanced, EditInlineNew, Config=Game, DefaultConfig)
			class UCoverageUClassInheritedFlagBaseObject : UObject
			{
				UPROPERTY(Config)
				int BaseConfigValue = 13;
			}

			UCLASS()
			class UCoverageUClassInheritedFlagChildObject : UCoverageUClassInheritedFlagBaseObject
			{
				UPROPERTY(Config)
				int ChildConfigValue = 17;
			}

			UCLASS(HideDropdown)
			class UCoverageUClassHiddenDropdownBaseObject : UObject
			{
			}

			UCLASS()
			class UCoverageUClassVisibleDropdownChildObject : UCoverageUClassHiddenDropdownBaseObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassInheritedFlagsAndConfig.as"), ScriptSource)));

		UClass* InheritedFlagBaseClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassInheritedFlagBaseObject"));
		UClass* InheritedFlagChildClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassInheritedFlagChildObject"));
		UClass* HiddenDropdownBaseClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassHiddenDropdownBaseObject"));
		UClass* VisibleDropdownChildClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassVisibleDropdownChildObject"));
		ASSERT_THAT(IsNotNull(InheritedFlagBaseClass, TEXT("Inherited flag base class should be generated")));
		ASSERT_THAT(IsNotNull(InheritedFlagChildClass, TEXT("Inherited flag child class should be generated")));
		ASSERT_THAT(IsNotNull(HiddenDropdownBaseClass, TEXT("HiddenDropdown base class should be generated")));
		ASSERT_THAT(IsNotNull(VisibleDropdownChildClass, TEXT("HiddenDropdown child class should be generated")));
		if (InheritedFlagBaseClass == nullptr || InheritedFlagChildClass == nullptr || HiddenDropdownBaseClass == nullptr || VisibleDropdownChildClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(InheritedFlagBaseClass->HasAnyClassFlags(CLASS_Config), TEXT("Config base should set CLASS_Config")));
		ASSERT_THAT(IsTrue(InheritedFlagBaseClass->HasAnyClassFlags(CLASS_DefaultConfig), TEXT("DefaultConfig base should set CLASS_DefaultConfig")));
		ASSERT_THAT(IsTrue(InheritedFlagBaseClass->HasAnyClassFlags(CLASS_Transient), TEXT("Transient base should set CLASS_Transient")));
		ASSERT_THAT(IsTrue(InheritedFlagBaseClass->HasAnyClassFlags(CLASS_Deprecated), TEXT("Deprecated base should set CLASS_Deprecated")));
		ASSERT_THAT(IsTrue(InheritedFlagBaseClass->HasAnyClassFlags(CLASS_DefaultToInstanced), TEXT("DefaultToInstanced base should set CLASS_DefaultToInstanced")));
		ASSERT_THAT(IsTrue(InheritedFlagBaseClass->HasAnyClassFlags(CLASS_EditInlineNew), TEXT("EditInlineNew base should set CLASS_EditInlineNew")));
		ASSERT_THAT(AreEqual(FName(TEXT("Game")), InheritedFlagBaseClass->ClassConfigName, TEXT("Config base should use Game config")));

		ASSERT_THAT(IsTrue(InheritedFlagChildClass->HasAnyClassFlags(CLASS_Config), TEXT("Config flag should be inherited by script subclasses")));
		ASSERT_THAT(IsTrue(InheritedFlagChildClass->HasAnyClassFlags(CLASS_DefaultConfig), TEXT("DefaultConfig should propagate to script subclasses with inherited config")));
		ASSERT_THAT(IsTrue(InheritedFlagChildClass->HasAnyClassFlags(CLASS_Transient), TEXT("Transient flag should be inherited by script subclasses")));
		ASSERT_THAT(IsTrue(InheritedFlagChildClass->HasAnyClassFlags(CLASS_Deprecated), TEXT("Deprecated flag should be inherited by script subclasses")));
		ASSERT_THAT(IsTrue(InheritedFlagChildClass->HasAnyClassFlags(CLASS_DefaultToInstanced), TEXT("DefaultToInstanced flag should be inherited by script subclasses")));
		ASSERT_THAT(IsTrue(InheritedFlagChildClass->HasAnyClassFlags(CLASS_EditInlineNew), TEXT("EditInlineNew flag should be inherited by script subclasses")));
		ASSERT_THAT(AreEqual(FName(TEXT("Game")), InheritedFlagChildClass->ClassConfigName, TEXT("Script subclass should inherit the parent ClassConfigName")));

		FProperty* ChildConfigProperty = InheritedFlagChildClass->FindPropertyByName(TEXT("ChildConfigValue"));
		ASSERT_THAT(IsNotNull(ChildConfigProperty, TEXT("Child config property should be generated")));
		if (ChildConfigProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ChildConfigProperty->HasAnyPropertyFlags(CPF_Config), TEXT("UPROPERTY(Config) should remain config in inherited config classes")));

		ASSERT_THAT(IsTrue(HiddenDropdownBaseClass->HasAnyClassFlags(CLASS_HideDropDown), TEXT("HideDropdown should set CLASS_HideDropDown on the declaring class")));
		ASSERT_THAT(IsFalse(VisibleDropdownChildClass->HasAnyClassFlags(CLASS_HideDropDown), TEXT("HideDropdown should not implicitly propagate to script subclasses")));
	}

	TEST_METHOD(UClassIgnoreCategoryKeywordsInSubclasses)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_IgnoreCategoryKeywordsInSubclasses"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(HideCategories="Rendering", meta=(AutoExpandCategories="Coverage", AutoCollapseCategories="Advanced", IgnoreCategoryKeywordsInSubclasses, HideFunctions="CoverageIgnoredFunction", SparseClassDataTypes="CoverageIgnoredSparseData"))
			class UCoverageUClassIgnoredCategoryBaseObject : UObject
			{
			}

			UCLASS()
			class UCoverageUClassIgnoredCategoryChildObject : UCoverageUClassIgnoredCategoryBaseObject
			{
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassIgnoreCategoryKeywordsInSubclasses.as"), ScriptSource)));

		UClass* IgnoredCategoryBaseClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassIgnoredCategoryBaseObject"));
		UClass* IgnoredCategoryChildClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassIgnoredCategoryChildObject"));
		ASSERT_THAT(IsNotNull(IgnoredCategoryBaseClass, TEXT("Ignore-category base class should be generated")));
		ASSERT_THAT(IsNotNull(IgnoredCategoryChildClass, TEXT("Ignore-category child class should be generated")));
		if (IgnoredCategoryBaseClass == nullptr || IgnoredCategoryChildClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("Rendering")), IgnoredCategoryBaseClass->GetMetaData(TEXT("HideCategories")), TEXT("Base HideCategories metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage")), IgnoredCategoryBaseClass->GetMetaData(TEXT("AutoExpandCategories")), TEXT("Base AutoExpandCategories metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Advanced")), IgnoredCategoryBaseClass->GetMetaData(TEXT("AutoCollapseCategories")), TEXT("Base AutoCollapseCategories metadata should round-trip")));
		ASSERT_THAT(IsTrue(IgnoredCategoryBaseClass->HasMetaData(TEXT("IgnoreCategoryKeywordsInSubclasses")), TEXT("Base IgnoreCategoryKeywordsInSubclasses metadata should be present")));

		ASSERT_THAT(IsFalse(IgnoredCategoryChildClass->HasMetaData(TEXT("HideCategories")), TEXT("IgnoreCategoryKeywordsInSubclasses should stop HideCategories inheritance")));
		ASSERT_THAT(IsFalse(IgnoredCategoryChildClass->HasMetaData(TEXT("AutoExpandCategories")), TEXT("IgnoreCategoryKeywordsInSubclasses should stop AutoExpandCategories inheritance")));
		ASSERT_THAT(IsFalse(IgnoredCategoryChildClass->HasMetaData(TEXT("AutoCollapseCategories")), TEXT("IgnoreCategoryKeywordsInSubclasses should stop AutoCollapseCategories inheritance")));
		ASSERT_THAT(AreEqual(FString(TEXT("CoverageIgnoredFunction")), IgnoredCategoryChildClass->GetMetaData(TEXT("HideFunctions")), TEXT("Non-category inherited metadata should still copy to subclasses")));
		ASSERT_THAT(AreEqual(FString(TEXT("CoverageIgnoredSparseData")), IgnoredCategoryChildClass->GetMetaData(TEXT("SparseClassDataTypes")), TEXT("SparseClassDataTypes should still copy to subclasses")));
	}
};

#endif
