#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "Misc/ScopeExit.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace ScriptClassStructureCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
TEST_CLASS_WITH_FLAGS(ScriptClassStructureCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
	static int32 CountDeclaredProperties(const UClass& ScriptClass)
	{
		int32 PropertyCount = 0;
		for (TFieldIterator<FProperty> It(&ScriptClass, EFieldIteratorFlags::ExcludeSuper); It; ++It)
		{
			++PropertyCount;
		}

		return PropertyCount;
	}
public:
	TEST_METHOD(FunctionOnlyClassCompilesAndExecutes)
	{
        FCurrentScriptClassRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Script class fixture owns the actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);

		static const FName ModuleName(TEXT("ASFunctionOnlyScriptClassStructure"));


		static const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class UFunctionOnlyScriptClass : UObject
			{
				UFUNCTION()
				int GetValue()
				{
					return 17;
				}
			}
			)AS"));

		UClass* ScriptClass = AngelscriptFunctionalTestUtils::CompileScriptModule(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("FunctionOnlyScriptClass.as"),
			ScriptSource,
			TEXT("UFunctionOnlyScriptClass"));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UASClass* ASClass = Cast<UASClass>(ScriptClass);
		ASSERT_THAT(IsNotNull(ASClass, TEXT("Function-only script class test case should generate a UASClass")));

		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(UObject::StaticClass()), TEXT("Function-only script class test case should remain UObject-derived")));
		ASSERT_THAT(AreEqual(0, ScriptClassStructureCoverage::CountDeclaredProperties(*ScriptClass), TEXT("Function-only script class test case should not synthesize any declared user properties")));
		ASSERT_THAT(IsNull(FindFProperty<FProperty>(ScriptClass, TEXT("UnexpectedProperty")), TEXT("Function-only script class test case should not expose undeclared properties")));

		UFunction* GetValueFunction = FindGeneratedFunction(ScriptClass, TEXT("GetValue"));
		ASSERT_THAT(IsNotNull(GetValueFunction, TEXT("Function-only script class test case should generate GetValue")));

		UObject* Instance = NewObject<UObject>(GetTransientPackage(), ScriptClass);
		ASSERT_THAT(IsNotNull(Instance, TEXT("Function-only script class test case should instantiate the generated class")));

		int32 Result = 0;
		ASSERT_THAT(IsTrue(
			ExecuteGeneratedIntEventOnGameThread(&Engine, Instance, GetValueFunction, Result),
			TEXT("Function-only script class test case should execute GetValue on the game thread")));

		ASSERT_THAT(AreEqual(17, Result, TEXT("Function-only script class test case should keep GetValue returning 17")));

	}

	TEST_METHOD(NamespacedUClassPublishesReflectionArtifacts)
	{
        FCurrentScriptClassRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Script class fixture owns the actual new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		FAngelscriptEngineScope EngineScope(Engine);

		static const FName ModuleName(TEXT("ASNamespacedScriptClassStructure"));


		static const FString ScriptSource = ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			namespace ScriptClassNamespace
			{
				UCLASS()
				class UNamespacedScriptClass : UObject
				{
					UPROPERTY()
					int StoredValue = 29;

					UFUNCTION()
					int GetStoredValue()
					{
						return StoredValue;
					}
				}
			}
			)AS"));

		UClass* ScriptClass = AngelscriptFunctionalTestUtils::CompileScriptModule(
			*TestRunner,
			Runtime,
			ModuleName,
			TEXT("NamespacedScriptClassStructure.as"),
			ScriptSource,
			TEXT("UNamespacedScriptClass"));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UASClass* ASClass = Cast<UASClass>(ScriptClass);
		ASSERT_THAT(IsNotNull(ASClass, TEXT("Namespaced script class test case should generate a UASClass")));
		ASSERT_THAT(IsTrue(ScriptClass->IsChildOf(UObject::StaticClass()), TEXT("Namespaced script class test case should remain UObject-derived")));
		ASSERT_THAT(AreEqual(1, ScriptClassStructureCoverage::CountDeclaredProperties(*ScriptClass), TEXT("Namespaced script class test case should expose exactly one declared user property")));

		UObject* DefaultObject = ScriptClass->GetDefaultObject();
		ASSERT_THAT(IsNotNull(DefaultObject, TEXT("Namespaced script class test case should publish a class default object")));
		if (DefaultObject == nullptr)
		{
			return;
		}

		int32 DefaultStoredValue = 0;
		if (!AngelscriptFunctionalTestUtils::ReadPropertyValue<FIntProperty>(*TestRunner, DefaultObject, TEXT("StoredValue"), DefaultStoredValue))
		{
			return;
		}

		UFunction* GetStoredValueFunction = FindGeneratedFunction(ScriptClass, TEXT("GetStoredValue"));
		ASSERT_THAT(IsNotNull(GetStoredValueFunction, TEXT("Namespaced script class test case should generate GetStoredValue")));
		if (GetStoredValueFunction == nullptr)
		{
			return;
		}

		UObject* Instance = NewObject<UObject>(GetTransientPackage(), ScriptClass);
		ASSERT_THAT(IsNotNull(Instance, TEXT("Namespaced script class test case should instantiate the generated UObject")));
		if (Instance == nullptr)
		{
			return;
		}

		int32 Result = 0;
		ASSERT_THAT(IsTrue(
			ExecuteGeneratedIntEventOnGameThread(&Engine, Instance, GetStoredValueFunction, Result),
			TEXT("Namespaced script class test case should execute GetStoredValue on the generated class")));

		ASSERT_THAT(AreEqual(29, DefaultStoredValue, TEXT("Namespaced script class test case should preserve the reflected property default")));
		ASSERT_THAT(AreEqual(29, Result, TEXT("Namespaced script class test case should execute the namespaced generated method")));
	}
};
}
#endif
