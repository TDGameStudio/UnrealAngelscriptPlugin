#include "CQTest.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Engine/EngineTypes.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalMacroFunctionCoveragePrivate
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
TEST_CLASS_WITH_FLAGS(OriginalMacroFunctionCoverage,"Angelscript.UnitTest.Bindings",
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
	TEST_METHOD(UFunctionSpecifiersMetadataAndConstReflection)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMacros_UFunctionSpecifiersMetadata"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMacrosUFunctionSpecifiersMetadata.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageMacrosFunctionSpecifiersActor : AActor
			{
				UPROPERTY()
				int StoredValue = 5;

				UFUNCTION()
				void SetStoredValue(int Value)
				{
					StoredValue = Value;
				}

				UFUNCTION()
				int GetStoredValue() const
				{
					return StoredValue;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Functions", CallInEditor, meta=(
					DisplayName="Visible Coverage Action",
					Keywords="coverage macro function",
					ToolTip="Full function tooltip",
					ShortToolTip="Short function tooltip",
					CompactNodeTitle="ACT",
					AdvancedDisplay="OptionalValue,OptionalLabel",
					WorldContext="Target",
					DefaultToSelf="Target",
					HidePin="Target",
					AutoCreateRefTerm="OptionalLabel"))
				void VisibleAction(UObject Target, int RequiredValue, int OptionalValue, const FString&in OptionalLabel)
				{
					StoredValue = RequiredValue + OptionalValue + OptionalLabel.Len();
					if (Target != nullptr)
					{
						StoredValue += 1;
					}
				}

				UFUNCTION(BlueprintPure, Category="Coverage|Functions", meta=(DisplayName="Read Coverage Value"))
				int ReadValue() const
				{
					return StoredValue;
				}

				UFUNCTION(Exec, Category="Coverage|Console")
				void CoverageConsoleCommand()
				{
					StoredValue = 77;
				}
			}
			)AS")),
			TEXT("ACoverageMacrosFunctionSpecifiersActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UFUNCTION specifier metadata actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* SetStoredValueFunction = RequireGeneratedFunction(ScriptClass, TEXT("SetStoredValue"));
		UFunction* GetStoredValueFunction = RequireGeneratedFunction(ScriptClass, TEXT("GetStoredValue"));
		ASSERT_THAT(IsNotNull(SetStoredValueFunction, TEXT("Plain UFUNCTION member should be generated")));
		ASSERT_THAT(IsNotNull(GetStoredValueFunction, TEXT("Plain const UFUNCTION member should be generated")));
		if (SetStoredValueFunction == nullptr || GetStoredValueFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(SetStoredValueFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("Plain UFUNCTION member should be BlueprintCallable through reflection")));
		ASSERT_THAT(IsFalse(SetStoredValueFunction->HasAnyFunctionFlags(FUNC_Const),
			TEXT("Plain non-const UFUNCTION member should not set FUNC_Const")));
		ASSERT_THAT(IsTrue(GetStoredValueFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("Plain const UFUNCTION member should be BlueprintCallable through reflection")));
		ASSERT_THAT(IsTrue(GetStoredValueFunction->HasAnyFunctionFlags(FUNC_Const),
			TEXT("Plain const UFUNCTION member should set FUNC_Const")));

		UFunction* VisibleActionFunction = RequireGeneratedFunction(ScriptClass, TEXT("VisibleAction"));
		ASSERT_THAT(IsNotNull(VisibleActionFunction, TEXT("BlueprintCallable metadata function should be generated")));
		if (VisibleActionFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(VisibleActionFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("BlueprintCallable should set FUNC_BlueprintCallable")));
		ASSERT_THAT(IsFalse(VisibleActionFunction->HasAnyFunctionFlags(FUNC_BlueprintPure),
			TEXT("BlueprintCallable action should not set FUNC_BlueprintPure")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|Functions")), VisibleActionFunction->GetMetaData(TEXT("Category")),
			TEXT("UFUNCTION Category metadata should round-trip")));
		ASSERT_THAT(IsTrue(VisibleActionFunction->HasMetaData(TEXT("CallInEditor")),
			TEXT("CallInEditor should be preserved as function metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Visible Coverage Action")), VisibleActionFunction->GetMetaData(TEXT("DisplayName")),
			TEXT("UFUNCTION DisplayName metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("coverage macro function")), VisibleActionFunction->GetMetaData(TEXT("Keywords")),
			TEXT("UFUNCTION Keywords metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Full function tooltip")), VisibleActionFunction->GetMetaData(TEXT("ToolTip")),
			TEXT("UFUNCTION ToolTip metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Short function tooltip")), VisibleActionFunction->GetMetaData(TEXT("ShortToolTip")),
			TEXT("UFUNCTION ShortToolTip metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("ACT")), VisibleActionFunction->GetMetaData(TEXT("CompactNodeTitle")),
			TEXT("UFUNCTION CompactNodeTitle metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("OptionalValue,OptionalLabel")), VisibleActionFunction->GetMetaData(TEXT("AdvancedDisplay")),
			TEXT("UFUNCTION AdvancedDisplay metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Target")), VisibleActionFunction->GetMetaData(TEXT("WorldContext")),
			TEXT("UFUNCTION WorldContext metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Target")), VisibleActionFunction->GetMetaData(TEXT("DefaultToSelf")),
			TEXT("UFUNCTION DefaultToSelf metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Target")), VisibleActionFunction->GetMetaData(TEXT("HidePin")),
			TEXT("UFUNCTION HidePin metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("OptionalLabel")), VisibleActionFunction->GetMetaData(TEXT("AutoCreateRefTerm")),
			TEXT("UFUNCTION AutoCreateRefTerm metadata should round-trip")));

		const TArray<FProperty*> VisibleActionParams = GetOrderedParameters(VisibleActionFunction);
		ASSERT_THAT(AreEqual(4, VisibleActionParams.Num(), TEXT("VisibleAction should expose four reflected parameters")));
		ASSERT_THAT(IsFalse(VisibleActionParams.IsValidIndex(0) && VisibleActionParams[0]->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("Target parameter should not be AdvancedDisplay")));
		ASSERT_THAT(IsFalse(VisibleActionParams.IsValidIndex(1) && VisibleActionParams[1]->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("RequiredValue parameter should not be AdvancedDisplay")));
		ASSERT_THAT(IsTrue(VisibleActionParams.IsValidIndex(2) && VisibleActionParams[2]->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("OptionalValue parameter should be AdvancedDisplay")));
		ASSERT_THAT(IsTrue(VisibleActionParams.IsValidIndex(3) && VisibleActionParams[3]->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("OptionalLabel parameter should be AdvancedDisplay")));

		UFunction* ReadValueFunction = RequireGeneratedFunction(ScriptClass, TEXT("ReadValue"));
		ASSERT_THAT(IsNotNull(ReadValueFunction, TEXT("BlueprintPure function should be generated")));
		if (ReadValueFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ReadValueFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("BlueprintPure should also be BlueprintCallable for reflection")));
		ASSERT_THAT(IsTrue(ReadValueFunction->HasAnyFunctionFlags(FUNC_BlueprintPure),
			TEXT("BlueprintPure should set FUNC_BlueprintPure")));
		ASSERT_THAT(IsTrue(ReadValueFunction->HasAnyFunctionFlags(FUNC_Const),
			TEXT("BlueprintPure const method should set FUNC_Const")));
		ASSERT_THAT(AreEqual(FString(TEXT("Read Coverage Value")), ReadValueFunction->GetMetaData(TEXT("DisplayName")),
			TEXT("BlueprintPure DisplayName metadata should round-trip")));

		UFunction* ConsoleCommandFunction = RequireGeneratedFunction(ScriptClass, TEXT("CoverageConsoleCommand"));
		ASSERT_THAT(IsNotNull(ConsoleCommandFunction, TEXT("Exec function should be generated")));
		if (ConsoleCommandFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ConsoleCommandFunction->HasAnyFunctionFlags(FUNC_Exec),
			TEXT("Exec should set FUNC_Exec")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|Console")), ConsoleCommandFunction->GetMetaData(TEXT("Category")),
			TEXT("Exec function Category metadata should round-trip")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("UFUNCTION specifier metadata actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FFunctionInvoker SetStoredValueInvoker(*TestRunner, Actor, TEXT("SetStoredValue"));
		ASSERT_THAT(IsTrue(SetStoredValueInvoker.IsValid(), TEXT("SetStoredValue should be invokable through reflection")));
		if (!SetStoredValueInvoker.IsValid())
		{
			return;
		}
		SetStoredValueInvoker.AddParam<int32>(12);
		ASSERT_THAT(IsTrue(SetStoredValueInvoker.Call(), TEXT("Plain UFUNCTION reflected invocation should succeed")));

		FFunctionInvoker GetStoredValueInvoker(*TestRunner, Actor, TEXT("GetStoredValue"));
		ASSERT_THAT(IsTrue(GetStoredValueInvoker.IsValid(), TEXT("GetStoredValue should be invokable through reflection")));
		if (!GetStoredValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(12, GetStoredValueInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Plain const UFUNCTION reflected invocation should read current state")));

		FFunctionInvoker VisibleActionInvoker(*TestRunner, Actor, TEXT("VisibleAction"));
		ASSERT_THAT(IsTrue(VisibleActionInvoker.IsValid(), TEXT("VisibleAction should be invokable through reflection")));
		if (!VisibleActionInvoker.IsValid())
		{
			return;
		}
		VisibleActionInvoker.AddParam<UObject*>(Actor);
		VisibleActionInvoker.AddParam<int32>(20);
		VisibleActionInvoker.AddParam<int32>(3);
		VisibleActionInvoker.AddParam<FString>(FString(TEXT("abcd")));
		ASSERT_THAT(IsTrue(VisibleActionInvoker.Call(), TEXT("BlueprintCallable reflected invocation should succeed")));

		FFunctionInvoker ReadValueInvoker(*TestRunner, Actor, TEXT("ReadValue"));
		ASSERT_THAT(IsTrue(ReadValueInvoker.IsValid(), TEXT("ReadValue should be invokable through reflection")));
		if (!ReadValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(28, ReadValueInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("BlueprintCallable invocation should update state visible to BlueprintPure getter")));

		FFunctionInvoker ConsoleCommandInvoker(*TestRunner, Actor, TEXT("CoverageConsoleCommand"));
		ASSERT_THAT(IsTrue(ConsoleCommandInvoker.IsValid(), TEXT("Exec function should be invokable through reflection")));
		if (!ConsoleCommandInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ConsoleCommandInvoker.Call(), TEXT("Exec reflected invocation should succeed")));

		FFunctionInvoker ReadAfterExecInvoker(*TestRunner, Actor, TEXT("ReadValue"));
		ASSERT_THAT(IsTrue(ReadAfterExecInvoker.IsValid(), TEXT("ReadValue should remain invokable after Exec")));
		if (!ReadAfterExecInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(77, ReadAfterExecInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Exec reflected invocation should update script actor state")));
	}

	TEST_METHOD(UFunctionRecursiveVirtualOverrideAndSuperCall)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMacros_UFunctionRecursiveVirtualSuper"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* BaseClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMacrosUFunctionRecursiveVirtualSuper.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UCLASS()
			class ACoverageMacrosFunctionVirtualBase : AActor
			{
				UPROPERTY()
				int TraceValue = 0;

				UFUNCTION(BlueprintEvent)
				int ComputeVirtual(int Value)
				{
					TraceValue = TraceValue * 10 + 1;
					return Value + 1;
				}

				UFUNCTION()
				int Factorial(int Value)
				{
					if (Value <= 1)
					{
						return 1;
					}

					return Value * Factorial(Value - 1);
				}

				UFUNCTION()
				int DispatchVirtual(int Value)
				{
					return ComputeVirtual(Value);
				}

				UFUNCTION()
				int BaseOnlyCompute(int Value)
				{
					TraceValue = TraceValue * 10 + 4;
					return Value + 4;
				}
			}

			UCLASS()
			class ACoverageMacrosFunctionVirtualChild : ACoverageMacrosFunctionVirtualBase
			{
				UFUNCTION(BlueprintOverride)
				int ComputeVirtual(int Value)
				{
					TraceValue = TraceValue * 10 + 2;
					return Value + 10;
				}

				UFUNCTION()
				int CallParentCompute(int Value)
				{
					return Super::BaseOnlyCompute(Value) + 100;
				}
			}
			)AS")),
			TEXT("ACoverageMacrosFunctionVirtualBase"));
		ASSERT_THAT(IsNotNull(BaseClass, TEXT("Recursive virtual UFUNCTION base class should compile")));
		if (BaseClass == nullptr)
		{
			return;
		}

		UClass* ChildClass = FindGeneratedClass(&Engine, TEXT("ACoverageMacrosFunctionVirtualChild"));
		ASSERT_THAT(IsNotNull(ChildClass, TEXT("Recursive virtual UFUNCTION child class should compile")));
		if (ChildClass == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ChildClass->IsChildOf(BaseClass), TEXT("Virtual UFUNCTION child should inherit from base")));

		UFunction* BaseComputeVirtualFunction = RequireGeneratedFunction(BaseClass, TEXT("ComputeVirtual"));
		UFunction* ChildComputeVirtualFunction = RequireGeneratedFunction(ChildClass, TEXT("ComputeVirtual"));
		UFunction* FactorialFunction = RequireGeneratedFunction(BaseClass, TEXT("Factorial"));
		UFunction* CallParentComputeFunction = RequireGeneratedFunction(ChildClass, TEXT("CallParentCompute"));
		ASSERT_THAT(IsNotNull(BaseComputeVirtualFunction, TEXT("Base BlueprintEvent UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ChildComputeVirtualFunction, TEXT("Child BlueprintOverride UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(FactorialFunction, TEXT("Recursive UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(CallParentComputeFunction, TEXT("Super:: caller UFUNCTION should be generated")));
		if (BaseComputeVirtualFunction == nullptr
			|| ChildComputeVirtualFunction == nullptr
			|| FactorialFunction == nullptr
			|| CallParentComputeFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(BaseComputeVirtualFunction->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("BlueprintEvent base function should set FUNC_BlueprintEvent")));
		ASSERT_THAT(IsTrue(ChildComputeVirtualFunction->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("BlueprintOverride child function should surface as FUNC_BlueprintEvent")));
		ASSERT_THAT(IsFalse(FactorialFunction->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("Plain recursive UFUNCTION should not set FUNC_BlueprintEvent")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* BaseActor = SpawnScriptActor(*TestRunner, Spawner, BaseClass);
		ASSERT_THAT(IsNotNull(BaseActor, TEXT("Recursive virtual base actor should spawn")));
		if (BaseActor == nullptr)
		{
			return;
		}

		AActor* ChildActor = SpawnScriptActor(*TestRunner, Spawner, ChildClass);
		ASSERT_THAT(IsNotNull(ChildActor, TEXT("Recursive virtual child actor should spawn")));
		if (ChildActor == nullptr)
		{
			return;
		}

		FFunctionInvoker BaseDispatchInvoker(*TestRunner, BaseActor, TEXT("DispatchVirtual"));
		ASSERT_THAT(IsTrue(BaseDispatchInvoker.IsValid(), TEXT("Base virtual dispatch should be invokable")));
		if (!BaseDispatchInvoker.IsValid())
		{
			return;
		}
		BaseDispatchInvoker.AddParam<int32>(7);
		ASSERT_THAT(AreEqual(8, BaseDispatchInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Base virtual dispatch should execute the parent implementation")));

		FFunctionInvoker FactorialInvoker(*TestRunner, ChildActor, TEXT("Factorial"));
		ASSERT_THAT(IsTrue(FactorialInvoker.IsValid(), TEXT("Recursive UFUNCTION should be invokable on child")));
		if (!FactorialInvoker.IsValid())
		{
			return;
		}
		FactorialInvoker.AddParam<int32>(5);
		ASSERT_THAT(AreEqual(120, FactorialInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Recursive UFUNCTION should call itself until the base case")));

		FFunctionInvoker ChildDispatchInvoker(*TestRunner, ChildActor, TEXT("DispatchVirtual"));
		ASSERT_THAT(IsTrue(ChildDispatchInvoker.IsValid(), TEXT("Inherited dispatch UFUNCTION should be invokable on child")));
		if (!ChildDispatchInvoker.IsValid())
		{
			return;
		}
		ChildDispatchInvoker.AddParam<int32>(7);
		ASSERT_THAT(AreEqual(17, ChildDispatchInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Inherited base call site should dispatch to child BlueprintOverride")));

		FFunctionInvoker ParentComputeInvoker(*TestRunner, ChildActor, TEXT("CallParentCompute"));
		ASSERT_THAT(IsTrue(ParentComputeInvoker.IsValid(), TEXT("Super:: caller should be invokable on child")));
		if (!ParentComputeInvoker.IsValid())
		{
			return;
		}
		ParentComputeInvoker.AddParam<int32>(7);
		ASSERT_THAT(AreEqual(111, ParentComputeInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Super:: call should execute the parent UFUNCTION implementation")));

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, BaseActor, TEXT("TraceValue"), 1,
			TEXT("Base actor trace should record the parent virtual implementation"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, ChildActor, TEXT("TraceValue"), 24,
			TEXT("Child actor trace should record child override then Super:: parent call"))));
	}
};
}
#endif
