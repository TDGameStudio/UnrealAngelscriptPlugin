#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
#include "RuntimePreprocessorTestUtils.h"
#include "ClassGenerator/ASClass.h"
#include "ClassGenerator/ASFunction.h"
#include "Components/ActorTestSpawner.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"
#include "Misc/ScopeExit.h"
#include "UObject/CoreNet.h"
#include "UObject/StructOnScope.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace ComponentProcessEventCoveragePrivate
{
    struct FCurrentComponentProcessEventRuntime
    {
        AngelscriptPreprocessorTestUtils::FRuntimeLiteralFixture Runtime;
        explicit FCurrentComponentProcessEventRuntime(FAutomationTestBase& Test):Runtime(Test){}
        FAngelscriptEngine* Start()
        {
            AngelscriptPreprocessorTestUtils::FCompileObservation Observation;
            if(!Runtime.Compile(TEXT("ASComponentProcessEventSeed"),TEXT("ASComponentProcessEventSeed.as"),TEXT("int ComponentProcessEventSeed(){return 1;}"),Observation))return nullptr;
            return FAngelscriptEngine::TryGetByScriptEngine(Runtime.CompiledOwner->GetScriptEngine());
        }
    };
    static UClass* CompileScriptModule(FAutomationTestBase& Test,FCurrentComponentProcessEventRuntime& Fixture,FName ModuleName,const FString& Filename,const FString& Source,FName ClassName)
    {
        const FString Path=Fixture.Runtime.Root/FString::Printf(TEXT("Compile-%d"),Fixture.Runtime.CompileIndex)/Filename;
        if(!Test.TestEqual(TEXT("Original component module matches filename"),FPaths::GetBaseFilename(Filename),ModuleName.ToString())
            ||!Test.TestTrue(TEXT("Original component source stays inside its Runtime scratch root"),FPaths::IsUnderDirectory(Path,Fixture.Runtime.Root))
            ||!Test.TestTrue(TEXT("Original component source reaches disk"),FFileHelper::SaveStringToFile(Source,*Path)))return nullptr;
        if(!Test.TestTrue(TEXT("Original component module is structurally published by current Runtime"),Fixture.Runtime.CompiledOwner->ReloadSources(EAngelscriptSourceReloadMode::Structural)==EAngelscriptSourceReloadResult::Applied))return nullptr;
        return Fixture.Runtime.CompiledOwner->FindScriptClass(ClassName.ToString());
    }
    static UFunction* FindGeneratedFunction(UClass* Class,FName Name)
    {
        return Class?Class->FindFunctionByName(Name):nullptr;
    }
	inline void BeginPlayActor(FAngelscriptEngine& Engine, AActor& Actor)
	{
		FAngelscriptEngineScope ActorScope(Engine, &Actor);

		if (!Actor.HasActorBegunPlay())
		{
			Actor.DispatchBeginPlay();
		}
	}
	template <typename PropertyType, typename ValueType>
	inline bool ReadPropertyValue(
		FAutomationTestBase& Test,
		UObject* Object,
		FName PropertyName,
		ValueType& OutValue)
	{
		if (!Test.TestNotNull(TEXT("Test object should be valid for reflected property reads"), Object))
		{
			return false;
		}

		PropertyType* Property = FindFProperty<PropertyType>(Object->GetClass(), PropertyName);
		if (!Test.TestNotNull(
			*FString::Printf(TEXT("Test property '%s' should exist"), *PropertyName.ToString()),
			Property))
		{
			return false;
		}

		OutValue = Property->GetPropertyValue_InContainer(Object);
		return true;
	}
TEST_CLASS_WITH_FLAGS(ComponentProcessEventCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
{
private:
inline static const FName ProcessEventModuleName = FName(TEXT("ComponentProcessEventValidate"));
inline static const FString ProcessEventFilename = FString(TEXT("ComponentProcessEventValidate.as"));
inline static const FName ProcessEventClassName = FName(TEXT("UComponentProcessEventValidate"));
inline static const FName ServerFunctionName = FName(TEXT("Server_RecordValue"));
inline static const FName ValidateFunctionName = FName(TEXT("Server_RecordValue_Validate"));
inline static const FName ValidateCallsPropertyName = FName(TEXT("ValidateCalls"));
inline static const FName BodyCallsPropertyName = FName(TEXT("BodyCalls"));
inline static const FName LastAcceptedValuePropertyName = FName(TEXT("LastAcceptedValue"));
static constexpr int32 AcceptedValue = 7;
static constexpr int32 RejectedValue = -3;

	static UActorComponent* CreateProcessEventTestCaseComponent(
	FAutomationTestBase& Test,
	AActor& OwnerActor,
	UClass* ComponentClass)
{
	FNoDiscardAsserter LocalAssert(Test);
	if (!LocalAssert.IsNotNull(ComponentClass, TEXT("Component ProcessEvent test case should compile to a valid component class")))
	{
		return nullptr;
	}

	UActorComponent* Component = NewObject<UActorComponent>(&OwnerActor, ComponentClass);
	if (!LocalAssert.IsNotNull(Component, TEXT("Component ProcessEvent test case should instantiate a runtime component")))
	{
		return nullptr;
	}

	OwnerActor.AddInstanceComponent(Component);
	Component->OnComponentCreated();
	Component->RegisterComponent();
	Component->Activate(true);

	UActorComponent* TypedComponent = Cast<UActorComponent>(Component);
	if (!LocalAssert.IsNotNull(TypedComponent, TEXT("Component ProcessEvent test case should instantiate a UActorComponent")))
	{
		return nullptr;
	}

	return TypedComponent;
}

static bool InvokeServerRecordValue(
	FAutomationTestBase& Test,
	FAngelscriptEngine& Engine,
	UActorComponent& Component,
	UFunction& Function,
	int32 InValue)
{
	FNoDiscardAsserter LocalAssert(Test);
	FStructOnScope FunctionParameters(&Function);
	uint8* ParametersMemory = FunctionParameters.GetStructMemory();
	if (!LocalAssert.IsNotNull(ParametersMemory, TEXT("Component ProcessEvent test case should allocate parameter storage")))
	{
		return false;
	}

	FIntProperty* ValueProperty = FindFProperty<FIntProperty>(&Function, TEXT("Value"));
	if (!LocalAssert.IsNotNull(ValueProperty, TEXT("Component ProcessEvent test case should expose the RPC value parameter")))
	{
		return false;
	}

	ValueProperty->SetPropertyValue_InContainer(ParametersMemory, InValue);

	FAngelscriptEngineScope ExecutionScope(Engine, &Component);
	Component.ProcessEvent(&Function, ParametersMemory);
	return true;
}

static bool ExpectIntPropertyValue(
	FAutomationTestBase& Test,
	UObject& Object,
	FName PropertyName,
	int32 ExpectedValue,
	const TCHAR* Context)
{
	int32 ActualValue = 0;
	if (!ReadPropertyValue<FIntProperty>(Test, &Object, PropertyName, ActualValue))
	{
		return false;
	}

	FNoDiscardAsserter LocalAssert(Test);
	return LocalAssert.AreEqual(ExpectedValue, ActualValue, Context);
}

public:
	TEST_METHOD(WithValidationRoutesValidateBeforeRpcBody)
	{
        FCurrentComponentProcessEventRuntime Runtime(*TestRunner);
        FAngelscriptEngine* CurrentEngine=Runtime.Start();
        ASSERT_THAT(IsNotNull(CurrentEngine,TEXT("Component ProcessEvent fixture owns new Runtime")));
        FAngelscriptEngine& Engine=*CurrentEngine;
		{ FAngelscriptEngineScope _AutoEngineScope(Engine);


		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Runtime,
			ProcessEventModuleName,
			ProcessEventFilename,
			TEXT(R"AS(
UCLASS()
class UComponentProcessEventValidate : UActorComponent
{
	UPROPERTY()
	int ValidateCalls = 0;

	UPROPERTY()
	int BodyCalls = 0;

	UPROPERTY()
	int LastAcceptedValue = -1;

	UFUNCTION(Server, WithValidation)
	void Server_RecordValue(int Value)
	{
		BodyCalls += 1;
		LastAcceptedValue = Value;
	}

	UFUNCTION()
	bool Server_RecordValue_Validate(int Value)
	{
		ValidateCalls += 1;
		return Value >= 0;
	}
}
)AS"),
			ProcessEventClassName);
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* ServerFunction = FindGeneratedFunction(ScriptClass, ServerFunctionName);
		UASFunction* GeneratedServerFunction = Cast<UASFunction>(ServerFunction);
		if (!this->Assert.IsNotNull(ServerFunction, TEXT("Component ProcessEvent test case should generate the server RPC"))
			|| !this->Assert.IsNotNull(GeneratedServerFunction, TEXT("Component ProcessEvent test case should expose the server RPC as UASFunction")))
		{
			return;
		}

		UFunction* ValidateFunction = GeneratedServerFunction->GetRuntimeValidateFunction();
		if (!this->Assert.IsNotNull(ValidateFunction, TEXT("Component ProcessEvent test case should cache the _Validate companion function")))
		{
			return;
		}

		ASSERT_THAT(IsTrue(ServerFunction->HasAnyFunctionFlags(FUNC_NetValidate), TEXT("Component ProcessEvent test case should mark the generated RPC as requiring validation")));
		ASSERT_THAT(IsTrue(ValidateFunction->GetFName() == ValidateFunctionName, TEXT("Component ProcessEvent test case should resolve the expected _Validate function")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor& HostActor = Spawner.SpawnActor<AActor>();
		UActorComponent* Component = CreateProcessEventTestCaseComponent(*TestRunner, HostActor, ScriptClass);
		if (Component == nullptr)
		{
			return;
		}

		BeginPlayActor(Engine, HostActor);

		RPC_ResetLastFailedReason();
		if (!InvokeServerRecordValue(*TestRunner, Engine, *Component, *ServerFunction, AcceptedValue))
		{
			return;
		}

		if (!ExpectIntPropertyValue(
				*TestRunner,
				*Component,
				ValidateCallsPropertyName,
				1,
				TEXT("Component ProcessEvent should call the _Validate companion before accepting the RPC"))
			|| !ExpectIntPropertyValue(
				*TestRunner,
				*Component,
				BodyCallsPropertyName,
				1,
				TEXT("Component ProcessEvent should execute the RPC body when validation passes"))
			|| !ExpectIntPropertyValue(
				*TestRunner,
				*Component,
				LastAcceptedValuePropertyName,
				AcceptedValue,
				TEXT("Component ProcessEvent should persist the accepted RPC payload")))
		{
			return;
		}

		ASSERT_THAT(IsTrue(RPC_GetLastFailedReason() == nullptr, TEXT("Component ProcessEvent should not record a validation failure for accepted input")));

		RPC_ResetLastFailedReason();
		if (!InvokeServerRecordValue(*TestRunner, Engine, *Component, *ServerFunction, RejectedValue))
		{
			return;
		}

		if (!ExpectIntPropertyValue(
				*TestRunner,
				*Component,
				ValidateCallsPropertyName,
				2,
				TEXT("Component ProcessEvent should call the _Validate companion again for rejected input"))
			|| !ExpectIntPropertyValue(
				*TestRunner,
				*Component,
				BodyCallsPropertyName,
				1,
				TEXT("Component ProcessEvent should not execute the RPC body when validation fails"))
			|| !ExpectIntPropertyValue(
				*TestRunner,
				*Component,
				LastAcceptedValuePropertyName,
				AcceptedValue,
				TEXT("Component ProcessEvent should preserve the last accepted payload after validation failure")))
		{
			return;
		}

		const TCHAR* FailedReason = RPC_GetLastFailedReason();
		if (!this->Assert.IsNotNull(FailedReason, TEXT("Component ProcessEvent should record the failed validation function name")))
		{
			return;
		}

		ASSERT_THAT(AreEqual(ValidateFunctionName.ToString(), FString(FailedReason), TEXT("Component ProcessEvent should report the _Validate function name on validation failure")));

		}
	}
};
}
#endif
