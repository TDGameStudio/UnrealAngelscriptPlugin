#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Engine/EngineTypes.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalBlueprintEventCoveragePrivate
{
using namespace ScriptClassCoverageUtils;
using namespace ScriptClassCoverageUtils::AngelscriptFunctionalTestUtils;
using namespace AngelscriptTestPropertyPaths;
struct FFunctionInvoker : AngelscriptBoundValueTest::FBoundValueUFunctionInvoker
{
    FAutomationTestBase& Test;bool ArgumentsValid=true;
    FFunctionInvoker(FAutomationTestBase& InTest,UObject* Object,const TCHAR* Name)
        :FBoundValueUFunctionInvoker(InTest,Object,Name,Object->FindFunction(FName(Name))),Test(InTest){}
    bool IsValid()const{return ArgumentsValid&&FBoundValueUFunctionInvoker::IsValid();}
    template<typename T> FFunctionInvoker& AddParam(const T& Value)
    {
        if(!ArgumentsValid)return *this;
        if constexpr(std::is_pointer_v<T> && std::is_base_of_v<UObject,std::remove_pointer_t<T>>)
        {
            FProperty* Property=nullptr;void* Storage=nullptr;
            if(!AddParamSlot(Property,Storage)){ArgumentsValid=false;return *this;}
            auto* ObjectProperty=CastField<FObjectPropertyBase>(Property);
            ArgumentsValid=Test.TestNotNull(TEXT("Actual UObject reflection argument"),ObjectProperty);
            if(!ArgumentsValid)return *this;
            ArgumentsValid=Test.TestTrue(TEXT("Original object argument matches reflected class"),!Value||Value->IsA(ObjectProperty->PropertyClass));
            if(ArgumentsValid)ObjectProperty->SetObjectPropertyValue(Storage,Value);
        }
        else FBoundValueUFunctionInvoker::AddParam<T>(Value);
        return *this;
    }
    bool Call(){return ArgumentsValid&&FBoundValueUFunctionInvoker::Call();}
    template<typename T>T CallAndReturn(T Fallback)
    {return ArgumentsValid?FBoundValueUFunctionInvoker::CallAndReturn<T>(Fallback):Fallback;}
};
TEST_CLASS_WITH_FLAGS(OriginalBlueprintEventCoverage,"Angelscript.UnitTest.Bindings",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
	static UFunction* RequireGeneratedFunction(UClass* ScriptClass, const TCHAR* FunctionName)
	{
		return ScriptClass != nullptr ? FindGeneratedFunction(ScriptClass, FName(FunctionName)) : nullptr;
	}

	static TArray<FProperty*> GetOrderedParameters(UFunction* Function)
	{
		TArray<FProperty*> Parameters;
		if (Function == nullptr)
		{
			return Parameters;
		}

		for (TFieldIterator<FProperty> It(Function); It; ++It)
		{
			FProperty* Property = *It;
			if (Property != nullptr
				&& Property->HasAnyPropertyFlags(CPF_Parm)
				&& !Property->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				Parameters.Add(Property);
			}
		}

		Parameters.Sort([](const FProperty& Left, const FProperty& Right)
		{
			return Left.GetOffset_ForUFunction() < Right.GetOffset_ForUFunction();
		});

		return Parameters;
	}

	static FProperty* GetSingleParameter(UFunction* Function)
	{
		const TArray<FProperty*> Parameters = GetOrderedParameters(Function);
		return Parameters.Num() == 1 ? Parameters[0] : nullptr;
	}

	static FProperty* FindScriptProperty(UClass* ScriptClass, const TCHAR* PropertyName)
	{
		return ScriptClass != nullptr ? ScriptClass->FindPropertyByName(FName(PropertyName)) : nullptr;
	}

	static FString GetClassMetadata(UClass* ScriptClass, const TCHAR* MetadataKey)
	{
		return ScriptClass != nullptr ? ScriptClass->GetMetaData(MetadataKey) : FString();
	}

	static FString GetParameterDisplayName(const FProperty* Parameter)
	{
		return Parameter != nullptr ? Parameter->GetMetaData(TEXT("DisplayName")) : FString();
	}

public:
	TEST_METHOD(BlueprintEventMetadataAndDispatch)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMacros_BlueprintEventMetadata"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoveragesMacrosBlueprintEventMetadata.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoveragesMacrosBlueprintEventActor : AActor
			{
				UPROPERTY()
				int EventCallCount = 0;

				UPROPERTY()
				int EventValue = 0;

				// BlueprintEvent - can be overridden by Blueprint child classes
				UFUNCTION(BlueprintEvent, Category="Events")
				void OnCustomEvent(int Value)
				{
					EventCallCount++;
					EventValue = Value;
				}

				// BlueprintEvent with return value
				UFUNCTION(BlueprintEvent, Category="Events")
				int CalculateValue(int Input)
				{
					return Input * 2;
				}

				// BlueprintEvent with multiple parameters
				UFUNCTION(BlueprintEvent, Category="Events")
				void OnComplexEvent(int IntParam, FString StringParam, FVector VectorParam)
				{
					EventCallCount += IntParam;
					EventValue = int(VectorParam.X);
				}

				// Function that would call the event (in real usage)
				UFUNCTION(BlueprintCallable, Category="Testing")
				void TriggerEvent(int Value)
				{
					OnCustomEvent(CalculateValue(Value));
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TriggerEvent(21);
				}
			}
			)AS")),
			TEXT("ACoveragesMacrosBlueprintEventActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("BlueprintEvent actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("BlueprintEvent actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// Verify function metadata
		UFunction* EventFunc = RequireGeneratedFunction(ScriptClass, TEXT("OnCustomEvent"));
		ASSERT_THAT(IsNotNull(EventFunc, TEXT("OnCustomEvent should exist")));
		if (EventFunc == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(EventFunc->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("OnCustomEvent should have BlueprintEvent flag")));

		UFunction* CalcFunc = RequireGeneratedFunction(ScriptClass, TEXT("CalculateValue"));
		ASSERT_THAT(IsNotNull(CalcFunc, TEXT("CalculateValue should exist")));
		if (CalcFunc == nullptr)
		{
			return;
		}

		UFunction* ComplexFunc = RequireGeneratedFunction(ScriptClass, TEXT("OnComplexEvent"));
		ASSERT_THAT(IsNotNull(ComplexFunc, TEXT("OnComplexEvent should exist")));
		if (ComplexFunc == nullptr)
		{
			return;
		}

		// Verify trigger function worked
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EventCallCount"), 1,
			TEXT("Event trigger function should increment counter")),
			TEXT("BlueprintEvent call count should verify")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EventValue"), 42,
			TEXT("Event trigger function should set value")),
			TEXT("BlueprintEvent value should verify")));
	}

	TEST_METHOD(BlueprintEventDefaultImplementations)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMacros_BlueprintEventDefaults"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMacrosBlueprintEventDefaults.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageMacrosBlueprintEventDefaultsActor : AActor
			{
				UPROPERTY()
				int NativeEventResult = 0;

				UPROPERTY()
				FString NativeEventString;

				// BlueprintEvent with default implementation
				UFUNCTION(BlueprintEvent, Category="Events")
				int ProcessNativeEvent(int Input)
				{
					// Default implementation - can be overridden in Blueprint
					return Input * 2;
				}

				// BlueprintEvent with string processing
				UFUNCTION(BlueprintEvent, Category="Events")
				FString FormatNativeEvent(const FString&in Input, int Count)
				{
					FString Result = Input;
					for (int i = 1; i < Count; i++)
					{
						Result = Result + " " + Input;
					}
					return Result;
				}

				// BlueprintEvent with void return
				UFUNCTION(BlueprintEvent, Category="Events")
				void ExecuteNativeEvent(int Value)
				{
					NativeEventResult = Value * 3;
				}

				// Function that calls native events
				UFUNCTION(BlueprintCallable, Category="Testing")
				void TestNativeEvents()
				{
					// Call native event with default implementation
					int Result = ProcessNativeEvent(10);
					NativeEventResult = Result;

					// Call string native event
					NativeEventString = FormatNativeEvent("Test", 3);

					// Call void native event
					ExecuteNativeEvent(5);
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					TestNativeEvents();
				}
			}
			)AS")),
			TEXT("ACoverageMacrosBlueprintEventDefaultsActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("BlueprintEvent defaults actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("BlueprintEvent defaults actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		// Verify native event function metadata
		UFunction* ProcessFunc = RequireGeneratedFunction(ScriptClass, TEXT("ProcessNativeEvent"));
		ASSERT_THAT(IsNotNull(ProcessFunc, TEXT("ProcessNativeEvent should exist")));
		if (ProcessFunc == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ProcessFunc->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("ProcessNativeEvent should have BlueprintEvent flag")));

		UFunction* FormatFunc = RequireGeneratedFunction(ScriptClass, TEXT("FormatNativeEvent"));
		ASSERT_THAT(IsNotNull(FormatFunc, TEXT("FormatNativeEvent should exist")));
		if (FormatFunc == nullptr)
		{
			return;
		}

		UFunction* ExecuteFunc = RequireGeneratedFunction(ScriptClass, TEXT("ExecuteNativeEvent"));
		ASSERT_THAT(IsNotNull(ExecuteFunc, TEXT("ExecuteNativeEvent should exist")));
		if (ExecuteFunc == nullptr)
		{
			return;
		}

		// Verify native event default implementations executed
		// Note: ExecuteNativeEvent overwrites NativeEventResult, so we check its result
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("NativeEventResult"), 15,
			TEXT("ExecuteNativeEvent should set result to 5 * 3 = 15")),
			TEXT("BlueprintEvent integer result should verify")));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("NativeEventString"),
			FString(TEXT("Test Test Test")), TEXT("FormatNativeEvent should repeat string")),
			TEXT("BlueprintEvent string result should verify")));
	}
};
}
#endif
