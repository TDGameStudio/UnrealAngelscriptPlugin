#include "CQTest.h"
#include "RuntimePreprocessorTestUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "GameFramework/Actor.h"
#include "UObject/Class.h"
#include "UObject/UnrealType.h"

#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS

using namespace AngelscriptPreprocessorTestUtils;
using namespace AngelscriptTestPropertyPaths;

TEST_CLASS_WITH_FLAGS(UClassObjectDefaultsCoverage, "Angelscript.UnitTest.Runtime",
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

    using FFunctionInvoker = AngelscriptBoundValueTest::FBoundValueUFunctionInvoker;
    template<typename Property, typename T>
    static bool SetByPath(FAutomationTestBase& Test, UObject* Object, const TCHAR* Path, const T& Value)
    { return AngelscriptTestPropertyPaths::WriteNativePropertyAtPath<Property, T>(Test, Object, Path, Value); }

	TEST_METHOD(UClassUObjectDefaultObjectAndMethodDispatch)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_UObjectDefaultObjectAndMethodDispatch"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(BlueprintType)
			class UCoverageUClassPlainDataObject : UObject
			{
				UPROPERTY()
				int Counter = 12;

				UPROPERTY()
				FString Label = "Seed";

				UFUNCTION()
				int AddCounter(int Value)
				{
					Counter += Value;
					return Counter;
				}

				UFUNCTION()
				FString BuildLabel(const FString&in Suffix)
				{
					return Label + "_" + Suffix;
				}
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassUObjectDefaultObjectAndMethodDispatch.as"), ScriptSource)));

		UClass* DataObjectClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassPlainDataObject"));
		ASSERT_THAT(IsNotNull(DataObjectClass, TEXT("Plain UObject UCLASS should be generated")));
		if (DataObjectClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(DataObjectClass->IsChildOf(UObject::StaticClass()), TEXT("Plain data UCLASS should inherit UObject")));
		ASSERT_THAT(IsFalse(DataObjectClass->IsChildOf(AActor::StaticClass()), TEXT("Plain data UCLASS should not be actor-derived")));
		ASSERT_THAT(AreEqual(FString(TEXT("true")), DataObjectClass->GetMetaData(TEXT("BlueprintType")), TEXT("BlueprintType should round-trip on pure UObject classes")));

		UObject* DefaultObject = DataObjectClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(DefaultObject, TEXT("Plain UObject UCLASS should expose a CDO")));
		if (DefaultObject == nullptr)
		{
			return;
		}

		FIntProperty* CounterProperty = FindFProperty<FIntProperty>(DataObjectClass, TEXT("Counter"));
		FStrProperty* LabelProperty = FindFProperty<FStrProperty>(DataObjectClass, TEXT("Label"));
		ASSERT_THAT(IsNotNull(CounterProperty, TEXT("Counter property should be reflected on the UObject class")));
		ASSERT_THAT(IsNotNull(LabelProperty, TEXT("Label property should be reflected on the UObject class")));
		if (CounterProperty == nullptr || LabelProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(12, CounterProperty->GetPropertyValue_InContainer(DefaultObject), TEXT("Counter default should propagate to the UObject CDO")));
		ASSERT_THAT(AreEqual(FString(TEXT("Seed")), LabelProperty->GetPropertyValue_InContainer(DefaultObject), TEXT("Label default should propagate to the UObject CDO")));

		UObject* Instance = NewObject<UObject>(GetTransientPackage(), DataObjectClass, TEXT("CoverageUClassPlainDataObject"), RF_Transient);
		ASSERT_THAT(IsNotNull(Instance, TEXT("Plain UObject UCLASS should instantiate through NewObject")));
		if (Instance == nullptr)
		{
			return;
		}

		FFunctionInvoker AddCounterInvoker(*TestRunner, Instance, TEXT("AddCounter"));
		ASSERT_THAT(IsTrue(AddCounterInvoker.IsValid(), TEXT("AddCounter should be invokable on the UObject instance")));
		if (!AddCounterInvoker.IsValid())
		{
			return;
		}
		AddCounterInvoker.AddParam<int32>(8);
		ASSERT_THAT(AreEqual(20, AddCounterInvoker.CallAndReturn<int32>(INDEX_NONE), TEXT("UObject UFUNCTION should mutate and return reflected state")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Instance, TEXT("Counter"), 20, TEXT("UObject UFUNCTION should persist the mutated counter"))));

		FFunctionInvoker BuildLabelInvoker(*TestRunner, Instance, TEXT("BuildLabel"));
		ASSERT_THAT(IsTrue(BuildLabelInvoker.IsValid(), TEXT("BuildLabel should be invokable on the UObject instance")));
		if (!BuildLabelInvoker.IsValid())
		{
			return;
		}
		BuildLabelInvoker.AddParam<FString>(FString(TEXT("Done")));
		ASSERT_THAT(AreEqual(FString(TEXT("Seed_Done")), BuildLabelInvoker.CallAndReturn<FString>(FString()), TEXT("UObject FString return should round-trip through reflection")));
	}

	TEST_METHOD(UClassDefaultObjectAndInstanceStateIndependence)
	{
		FRuntimeLiteralFixture Runtime(*TestRunner);
		static const FName ModuleName(TEXT("ASCoverageUClass_DefaultObjectInstanceIndependence"));

		const FString ScriptSource = TEXT(R"AS(
			UCLASS(BlueprintType)
			class UCoverageUClassDefaultObjectProbe : UObject
			{
				UPROPERTY()
				int Counter = 12;

				UPROPERTY()
				FString Label = "Seed";
			}
			)AS");

		ASSERT_THAT(IsTrue(CompileUClassFixture(*TestRunner, Runtime, ModuleName, TEXT("ASCoverageUClassDefaultObjectInstanceIndependence.as"), ScriptSource)));

		UClass* ProbeClass = Runtime.CompiledOwner->FindScriptClass(TEXT("UCoverageUClassDefaultObjectProbe"));
		ASSERT_THAT(IsNotNull(ProbeClass, TEXT("Default object probe class should be generated")));
		if (ProbeClass == nullptr)
		{
			return;
		}

		UObject* DefaultObject = ProbeClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(DefaultObject, TEXT("Default object probe should expose a CDO")));
		if (DefaultObject == nullptr)
		{
			return;
		}

		FIntProperty* CounterProperty = FindFProperty<FIntProperty>(ProbeClass, TEXT("Counter"));
		FStrProperty* LabelProperty = FindFProperty<FStrProperty>(ProbeClass, TEXT("Label"));
		ASSERT_THAT(IsNotNull(CounterProperty, TEXT("Counter property should be reflected on the default object probe")));
		ASSERT_THAT(IsNotNull(LabelProperty, TEXT("Label property should be reflected on the default object probe")));
		if (CounterProperty == nullptr || LabelProperty == nullptr)
		{
			return;
		}

		UObject* ExistingInstance = NewObject<UObject>(GetTransientPackage(), ProbeClass, TEXT("CoverageUClassDefaultObjectExisting"), RF_Transient);
		ASSERT_THAT(IsNotNull(ExistingInstance, TEXT("Default object probe should instantiate before CDO mutation")));
		if (ExistingInstance == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, ExistingInstance, TEXT("Counter"), 12,
			TEXT("Initial instance should copy the script CDO int default"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, ExistingInstance, TEXT("Label"), FString(TEXT("Seed")),
			TEXT("Initial instance should copy the script CDO string default"))));

		CounterProperty->SetPropertyValue_InContainer(DefaultObject, 77);
		LabelProperty->SetPropertyValue_InContainer(DefaultObject, FString(TEXT("CDO")));

		UObject* InstanceAfterCDOMutation = NewObject<UObject>(GetTransientPackage(), ProbeClass, TEXT("CoverageUClassDefaultObjectAfterCDO"), RF_Transient);
		ASSERT_THAT(IsNotNull(InstanceAfterCDOMutation, TEXT("Default object probe should instantiate after CDO mutation")));
		if (InstanceAfterCDOMutation == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, InstanceAfterCDOMutation, TEXT("Counter"), 77,
			TEXT("New instances should copy the mutated CDO int value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, InstanceAfterCDOMutation, TEXT("Label"), FString(TEXT("CDO")),
			TEXT("New instances should copy the mutated CDO string value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, ExistingInstance, TEXT("Counter"), 12,
			TEXT("Existing instances should not be retroactively changed by CDO mutation"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, ExistingInstance, TEXT("Label"), FString(TEXT("Seed")),
			TEXT("Existing string defaults should not be retroactively changed by CDO mutation"))));

		ASSERT_THAT(IsTrue(SetByPath<FIntProperty, int32>(*TestRunner, InstanceAfterCDOMutation, TEXT("Counter"), 99)));
		ASSERT_THAT(IsTrue(SetByPath<FStrProperty, FString>(*TestRunner, InstanceAfterCDOMutation, TEXT("Label"), FString(TEXT("Instance")))));

		ASSERT_THAT(AreEqual(77, CounterProperty->GetPropertyValue_InContainer(DefaultObject),
			TEXT("Instance int mutation should not write back to the CDO")));
		ASSERT_THAT(AreEqual(FString(TEXT("CDO")), LabelProperty->GetPropertyValue_InContainer(DefaultObject),
			TEXT("Instance string mutation should not write back to the CDO")));

		UObject* InstanceAfterInstanceMutation = NewObject<UObject>(GetTransientPackage(), ProbeClass, TEXT("CoverageUClassDefaultObjectAfterInstance"), RF_Transient);
		ASSERT_THAT(IsNotNull(InstanceAfterInstanceMutation, TEXT("Default object probe should instantiate after instance mutation")));
		if (InstanceAfterInstanceMutation == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, InstanceAfterInstanceMutation, TEXT("Counter"), 77,
			TEXT("Later instances should continue copying the CDO int value, not a prior instance value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, InstanceAfterInstanceMutation, TEXT("Label"), FString(TEXT("CDO")),
			TEXT("Later instances should continue copying the CDO string value, not a prior instance value"))));
	}
};

#endif
