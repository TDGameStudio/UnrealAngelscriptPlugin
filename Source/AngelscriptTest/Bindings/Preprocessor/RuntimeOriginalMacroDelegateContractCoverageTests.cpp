#include "CQTest.h"
#include "RuntimeCompilerStringMetadataUtils.h"
#include "Core/AngelscriptDescriptors.h"
#include "RuntimeScriptClassCoverageUtils.h"
#include "RuntimeBoundValueTestInvokers.h"
#include "RuntimeTestPropertyPaths.h"
#include "Engine/EngineTypes.h"
#include "Components/ActorTestSpawner.h"
#include "GameFramework/Actor.h"
#include "UObject/UObjectGlobals.h"
#if WITH_EDITOR && WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace OriginalMacroDelegateContractCoveragePrivate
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
#if 0 // Both complete original methods retain their removed-keyword expectations and all later checks.
TEST_CLASS_WITH_FLAGS(OriginalMacroDelegateContractCoverage,"Angelscript.UnitTest.Bindings",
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
	TEST_METHOD(ScriptDelegateReflectsUDelegateFunction)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMacros_ScriptDelegateReflection"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMacrosScriptDelegateReflection.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			delegate void FCoverageMacroSignal(int Value);

			UCLASS()
			class ACoverageMacrosDelegateActor : AActor
			{
				UPROPERTY()
				FCoverageMacroSignal Signal;
			}
			)AS")),
			TEXT("ACoverageMacrosDelegateActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Script delegate carrier should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		const TSharedPtr<FAngelscriptDelegateDesc> DelegateDesc = Engine.GetDelegate(TEXT("FCoverageMacroSignal"));
		ASSERT_THAT(IsTrue(DelegateDesc.IsValid(), TEXT("Script delegate should register an engine delegate descriptor")));
		ASSERT_THAT(IsTrue(DelegateDesc.IsValid() && !DelegateDesc->bIsMulticast,
			TEXT("delegate keyword should create a single-cast delegate")));
		UFunction* DelegateFunction = DelegateDesc.IsValid() ? DelegateDesc->Function : nullptr;
		ASSERT_THAT(IsNotNull(DelegateFunction, TEXT("Script delegate should materialize a UDelegateFunction")));
		if (DelegateFunction == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(DelegateFunction != nullptr && DelegateFunction->IsA<UDelegateFunction>(),
			TEXT("Generated delegate signature should be a UDelegateFunction")));

		FProperty* DelegateParam = GetSingleParameter(DelegateFunction);
		ASSERT_THAT(IsNotNull(DelegateParam, TEXT("Delegate signature should expose its Value parameter")));
		if (DelegateParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FName(TEXT("Value")), DelegateParam->GetFName(),
			TEXT("Delegate signature parameter name should round-trip")));
		ASSERT_THAT(IsNotNull(CastField<FIntProperty>(DelegateParam),
			TEXT("Delegate signature Value parameter should be reflected as an int")));

		FDelegateProperty* SignalProperty = CastField<FDelegateProperty>(FindScriptProperty(ScriptClass, TEXT("Signal")));
		ASSERT_THAT(IsNotNull(SignalProperty, TEXT("Delegate UPROPERTY should reflect as FDelegateProperty")));
		if (SignalProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(DelegateFunction, SignalProperty->SignatureFunction.Get(),
			TEXT("Delegate property should target the generated UDelegateFunction")));
	}

	TEST_METHOD(ReflectionMacroCombination)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMacros_ReflectionCombination"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMacrosReflectionCombination.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UENUM(BlueprintType)
			enum ECoverageMacroCombinedState
			{
				Ready UMETA(DisplayName="Ready State"),
				Blocked UMETA(Hidden)
			}

			delegate void FCoverageMacroCombinedSignal(int Value);

			USTRUCT(BlueprintType)
			struct FCoverageMacroCombinedPayload
			{
				UPROPERTY()
				int Amount = 0;
			}

			UCLASS(BlueprintType, meta=(CoverageCombinedKey="CombinedValue"))
			class ACoverageMacrosCombinedActor : AActor
			{
				UPROPERTY(meta=(CoveragePropertyKey="CombinedProperty"))
				FCoverageMacroCombinedPayload Payload;

				UPROPERTY()
				ECoverageMacroCombinedState State = ECoverageMacroCombinedState::Ready;

				UPROPERTY()
				FCoverageMacroCombinedSignal Signal;

				UPROPERTY()
				int RuntimeResult = 0;

				UFUNCTION(BlueprintCallable, meta=(CoverageFunctionKey="CombinedFunction"))
				int ApplyPayload(int Bonus)
				{
					RuntimeResult = Payload.Amount + Bonus;
					if (State == ECoverageMacroCombinedState::Ready)
					{
						RuntimeResult += 1;
					}
					return RuntimeResult;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Payload.Amount = 20;
					ApplyPayload(21);
				}
			}
			)AS")),
			TEXT("ACoverageMacrosCombinedActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Combined reflection macro actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("CombinedValue")), GetClassMetadata(ScriptClass, TEXT("CoverageCombinedKey")),
			TEXT("Combined UCLASS metadata should round-trip")));

		FStructProperty* PayloadProperty = CastField<FStructProperty>(FindScriptProperty(ScriptClass, TEXT("Payload")));
		ASSERT_THAT(IsNotNull(PayloadProperty, TEXT("Combined USTRUCT property should reflect as FStructProperty")));
		if (PayloadProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("CombinedProperty")),
			PayloadProperty->GetMetaData(TEXT("CoveragePropertyKey")),
			TEXT("Combined UPROPERTY metadata should round-trip")));

		FEnumProperty* StateProperty = CastField<FEnumProperty>(FindScriptProperty(ScriptClass, TEXT("State")));
		ASSERT_THAT(IsNotNull(StateProperty, TEXT("Combined UENUM property should reflect as FEnumProperty")));
		if (StateProperty == nullptr)
		{
			return;
		}

		UEnum* StateEnum = StateProperty->GetEnum();
		ASSERT_THAT(IsNotNull(StateEnum, TEXT("Combined enum property should expose its UEnum")));
		if (StateEnum == nullptr)
		{
			return;
		}

		const int32 ReadyStateIndex = StateEnum->GetIndexByNameString(TEXT("Ready"));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, ReadyStateIndex,
			TEXT("Combined enum should expose the Ready enumerator")));
		ASSERT_THAT(AreEqual(FString(TEXT("Ready State")),
			StateEnum != nullptr && ReadyStateIndex != INDEX_NONE ? StateEnum->GetMetaData(TEXT("DisplayName"), ReadyStateIndex) : FString(),
			TEXT("Combined UMETA DisplayName should round-trip")));

		const TSharedPtr<FAngelscriptDelegateDesc> DelegateDesc = Engine.GetDelegate(TEXT("FCoverageMacroCombinedSignal"));
		ASSERT_THAT(IsTrue(DelegateDesc.IsValid(), TEXT("Combined delegate should register an engine delegate descriptor")));
		UFunction* DelegateFunction = DelegateDesc.IsValid() ? DelegateDesc->Function : nullptr;
		ASSERT_THAT(IsNotNull(DelegateFunction, TEXT("Combined delegate should materialize a UDelegateFunction")));
		if (DelegateFunction == nullptr)
		{
			return;
		}

		FDelegateProperty* SignalProperty = CastField<FDelegateProperty>(FindScriptProperty(ScriptClass, TEXT("Signal")));
		ASSERT_THAT(IsNotNull(SignalProperty, TEXT("Combined delegate property should reflect as FDelegateProperty")));
		if (SignalProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(DelegateFunction, SignalProperty->SignatureFunction.Get(),
			TEXT("Combined delegate property should target the generated UDelegateFunction")));

		UFunction* ApplyPayloadFunction = RequireGeneratedFunction(ScriptClass, TEXT("ApplyPayload"));
		ASSERT_THAT(IsNotNull(ApplyPayloadFunction, TEXT("Combined UFUNCTION should be reflected")));
		if (ApplyPayloadFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("CombinedFunction")),
			ApplyPayloadFunction->GetMetaData(TEXT("CoverageFunctionKey")),
			TEXT("Combined UFUNCTION metadata should round-trip")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Combined reflection macro actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		const bool bRuntimeResultMatched = VerifyByPath<FIntProperty, int32>(
			*TestRunner,
			Actor,
			TEXT("RuntimeResult"),
			42,
			TEXT("Combined macro runtime path should execute BeginPlay and UFUNCTION"));
		ASSERT_THAT(IsTrue(bRuntimeResultMatched, TEXT("Combined runtime result should match")));

		FFunctionInvoker ApplyPayloadInvoker(*TestRunner, Actor, TEXT("ApplyPayload"));
		ASSERT_THAT(IsTrue(ApplyPayloadInvoker.IsValid(), TEXT("Combined ApplyPayload should be invokable through reflection")));
		if (!ApplyPayloadInvoker.IsValid())
		{
			return;
		}
		ApplyPayloadInvoker.AddParam<int32>(5);
		ASSERT_THAT(AreEqual(26, ApplyPayloadInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Combined reflected UFUNCTION invocation should consume USTRUCT and UENUM state")));
	}
};
#endif
static bool CheckRemovedKeyword(FAutomationTestBase& Test,const FString& Source,int32 Row)
{
    CompilerStringMetadataUtils::FCurrentCompilerStringRuntime Fixture(Test);auto* Engine=Fixture.Start();
    if(!Test.TestNotNull(TEXT("Removed syntax control owns actual Runtime"),Engine))return false;
    FAngelscriptEngineScope Scope(*Engine);const int32 Before=Fixture.Runtime.CompiledOwner->GetPublishedModuleCount();
    CompilerStringMetadataUtils::FAngelscriptCompileTraceSummary Summary;
    const bool Applied=CompilerStringMetadataUtils::CompileModuleWithSummary(&Fixture,ECompileType::FullReload,
        TEXT("CurrentRemovedDelegate"),TEXT("CurrentRemovedDelegate.as"),Source,true,Summary,true);
    bool Passed=Test.TestFalse(TEXT("Exact complete original source rejects removed keyword"),Applied);
    Passed&=Test.TestTrue(TEXT("Original source actually preprocesses"),Summary.bUsedPreprocessor);
    Passed&=Test.TestEqual(TEXT("Original source returns actual compile error"),Summary.CompileResult,ECompileResult::Error);
    Passed&=Test.TestTrue(TEXT("Actual primary diagnostic points to old delegate keyword"),Summary.Diagnostics.ContainsByPredicate([&](const auto& D)
    {
        TArray<FString> Lines;D.Message.ParseIntoArrayLines(Lines);
        return D.bIsError&&D.Row==Row&&D.Column==1&&FPaths::GetCleanFilename(D.Section)==TEXT("CurrentRemovedDelegate.as")
            &&Lines.Num()>0&&Lines[0]==TEXT("removed delegate or event keyword");
    }));
    if(!Passed)for(const auto& D:Summary.Diagnostics)Test.AddInfo(FString::Printf(TEXT("RemovedDelegateDiagnostic %s:%d:%d %s"),*D.Section,D.Row,D.Column,*D.Message));
    Passed&=Test.TestTrue(TEXT("Removed syntax leaves existing Runtime ready"),Fixture.Runtime.CompiledOwner->IsReady());
    Passed&=Test.TestEqual(TEXT("Removed syntax publishes no new module"),Fixture.Runtime.CompiledOwner->GetPublishedModuleCount(),Before);
    const auto Rejected=Engine->GetModuleByModuleName(TEXT("CurrentRemovedDelegate"));
    Passed&=Test.TestTrue(TEXT("Removed source has no active executable"),!Rejected.IsValid()||!Rejected->ScriptModule);
    return Passed;
}
TEST_CLASS_WITH_FLAGS(CurrentMacroDelegateContracts,"Angelscript.UnitTest.Bindings",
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
	TEST_METHOD(CurrentDynamicDelegateReflectsSignatureAndProperty)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMacros_ScriptDelegateReflection"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMacrosScriptDelegateReflection.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			DECLARE_DYNAMIC_DELEGATE_OneParam(FCoverageMacroSignal, int, Value);

			UCLASS()
			class ACoverageMacrosDelegateActor : AActor
			{
				UPROPERTY()
				FCoverageMacroSignal Signal;
			}
			)AS")),
			TEXT("ACoverageMacrosDelegateActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Script delegate carrier should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		const TSharedPtr<FAngelscriptDelegateDesc> DelegateDesc = Engine.GetDelegate(TEXT("FCoverageMacroSignal"));
		ASSERT_THAT(IsTrue(DelegateDesc.IsValid(), TEXT("Script delegate should register an engine delegate descriptor")));
		ASSERT_THAT(IsTrue(DelegateDesc.IsValid() && !DelegateDesc->bIsMulticast,
			TEXT("dynamic DECLARE spelling should create a single-cast delegate")));
		UFunction* DelegateFunction = DelegateDesc.IsValid() ? DelegateDesc->Function : nullptr;
		ASSERT_THAT(IsNotNull(DelegateFunction, TEXT("Script delegate should materialize a UDelegateFunction")));
		if (DelegateFunction == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(DelegateFunction != nullptr && DelegateFunction->IsA<UDelegateFunction>(),
			TEXT("Generated delegate signature should be a UDelegateFunction")));

		FProperty* DelegateParam = GetSingleParameter(DelegateFunction);
		ASSERT_THAT(IsNotNull(DelegateParam, TEXT("Delegate signature should expose its Value parameter")));
		if (DelegateParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FName(TEXT("Value")), DelegateParam->GetFName(),
			TEXT("Delegate signature parameter name should round-trip")));
		ASSERT_THAT(IsNotNull(CastField<FIntProperty>(DelegateParam),
			TEXT("Delegate signature Value parameter should be reflected as an int")));

		FDelegateProperty* SignalProperty = CastField<FDelegateProperty>(FindScriptProperty(ScriptClass, TEXT("Signal")));
		ASSERT_THAT(IsNotNull(SignalProperty, TEXT("Delegate UPROPERTY should reflect as FDelegateProperty")));
		if (SignalProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(DelegateFunction, SignalProperty->SignatureFunction.Get(),
			TEXT("Delegate property should target the generated UDelegateFunction")));
	}

	TEST_METHOD(CurrentCombinedMacrosPublishAndExecuteWithDynamicDelegate)
	{
		FCurrentScriptClassRuntime Fixture(*TestRunner);auto* EnginePtr=Fixture.Start();
        ASSERT_THAT(IsNotNull(EnginePtr));if(!EnginePtr)return;
        FAngelscriptEngine& Engine=*EnginePtr;
		FAngelscriptEngineScope Scope(Engine);

		static const FName ModuleName(TEXT("ASCoverageMacros_ReflectionCombination"));
		ON_SCOPE_EXIT
		{
			Engine.DiscardModule(*ModuleName.ToString());
		};

		UClass* ScriptClass = CompileScriptModule(
			*TestRunner,
			Fixture,
			ModuleName,
			TEXT("ASCoverageMacrosReflectionCombination.as"),
			ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UENUM(BlueprintType)
			enum ECoverageMacroCombinedState
			{
				Ready UMETA(DisplayName="Ready State"),
				Blocked UMETA(Hidden)
			}

			DECLARE_DYNAMIC_DELEGATE_OneParam(FCoverageMacroCombinedSignal, int, Value);

			USTRUCT(BlueprintType)
			struct FCoverageMacroCombinedPayload
			{
				UPROPERTY()
				int Amount = 0;
			}

			UCLASS(BlueprintType, meta=(CoverageCombinedKey="CombinedValue"))
			class ACoverageMacrosCombinedActor : AActor
			{
				UPROPERTY(meta=(CoveragePropertyKey="CombinedProperty"))
				FCoverageMacroCombinedPayload Payload;

				UPROPERTY()
				ECoverageMacroCombinedState State = ECoverageMacroCombinedState::Ready;

				UPROPERTY()
				FCoverageMacroCombinedSignal Signal;

				UPROPERTY()
				int RuntimeResult = 0;

				UFUNCTION(BlueprintCallable, meta=(CoverageFunctionKey="CombinedFunction"))
				int ApplyPayload(int Bonus)
				{
					RuntimeResult = Payload.Amount + Bonus;
					if (State == ECoverageMacroCombinedState::Ready)
					{
						RuntimeResult += 1;
					}
					return RuntimeResult;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Payload.Amount = 20;
					ApplyPayload(21);
				}
			}
			)AS")),
			TEXT("ACoverageMacrosCombinedActor"));
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Combined reflection macro actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("CombinedValue")), GetClassMetadata(ScriptClass, TEXT("CoverageCombinedKey")),
			TEXT("Combined UCLASS metadata should round-trip")));

		FStructProperty* PayloadProperty = CastField<FStructProperty>(FindScriptProperty(ScriptClass, TEXT("Payload")));
		ASSERT_THAT(IsNotNull(PayloadProperty, TEXT("Combined USTRUCT property should reflect as FStructProperty")));
		if (PayloadProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("CombinedProperty")),
			PayloadProperty->GetMetaData(TEXT("CoveragePropertyKey")),
			TEXT("Combined UPROPERTY metadata should round-trip")));

		FEnumProperty* StateProperty = CastField<FEnumProperty>(FindScriptProperty(ScriptClass, TEXT("State")));
		ASSERT_THAT(IsNotNull(StateProperty, TEXT("Combined UENUM property should reflect as FEnumProperty")));
		if (StateProperty == nullptr)
		{
			return;
		}

		UEnum* StateEnum = StateProperty->GetEnum();
		ASSERT_THAT(IsNotNull(StateEnum, TEXT("Combined enum property should expose its UEnum")));
		if (StateEnum == nullptr)
		{
			return;
		}

		const int32 ReadyStateIndex = StateEnum->GetIndexByNameString(TEXT("Ready"));
		ASSERT_THAT(AreNotEqual(INDEX_NONE, ReadyStateIndex,
			TEXT("Combined enum should expose the Ready enumerator")));
		ASSERT_THAT(AreEqual(FString(TEXT("Ready State")),
			StateEnum != nullptr && ReadyStateIndex != INDEX_NONE ? StateEnum->GetMetaData(TEXT("DisplayName"), ReadyStateIndex) : FString(),
			TEXT("Combined UMETA DisplayName should round-trip")));

		const TSharedPtr<FAngelscriptDelegateDesc> DelegateDesc = Engine.GetDelegate(TEXT("FCoverageMacroCombinedSignal"));
		ASSERT_THAT(IsTrue(DelegateDesc.IsValid(), TEXT("Combined delegate should register an engine delegate descriptor")));
		UFunction* DelegateFunction = DelegateDesc.IsValid() ? DelegateDesc->Function : nullptr;
		ASSERT_THAT(IsNotNull(DelegateFunction, TEXT("Combined delegate should materialize a UDelegateFunction")));
		if (DelegateFunction == nullptr)
		{
			return;
		}

		FDelegateProperty* SignalProperty = CastField<FDelegateProperty>(FindScriptProperty(ScriptClass, TEXT("Signal")));
		ASSERT_THAT(IsNotNull(SignalProperty, TEXT("Combined delegate property should reflect as FDelegateProperty")));
		if (SignalProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(DelegateFunction, SignalProperty->SignatureFunction.Get(),
			TEXT("Combined delegate property should target the generated UDelegateFunction")));

		UFunction* ApplyPayloadFunction = RequireGeneratedFunction(ScriptClass, TEXT("ApplyPayload"));
		ASSERT_THAT(IsNotNull(ApplyPayloadFunction, TEXT("Combined UFUNCTION should be reflected")));
		if (ApplyPayloadFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("CombinedFunction")),
			ApplyPayloadFunction->GetMetaData(TEXT("CoverageFunctionKey")),
			TEXT("Combined UFUNCTION metadata should round-trip")));

		FActorTestSpawner Spawner;
		Spawner.InitializeGameSubsystems();
		AActor* Actor = SpawnScriptActor(*TestRunner, Spawner, ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Combined reflection macro actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		BeginPlayActor(Engine, *Actor);

		const bool bRuntimeResultMatched = VerifyByPath<FIntProperty, int32>(
			*TestRunner,
			Actor,
			TEXT("RuntimeResult"),
			42,
			TEXT("Combined macro runtime path should execute BeginPlay and UFUNCTION"));
		ASSERT_THAT(IsTrue(bRuntimeResultMatched, TEXT("Combined runtime result should match")));

		FFunctionInvoker ApplyPayloadInvoker(*TestRunner, Actor, TEXT("ApplyPayload"));
		ASSERT_THAT(IsTrue(ApplyPayloadInvoker.IsValid(), TEXT("Combined ApplyPayload should be invokable through reflection")));
		if (!ApplyPayloadInvoker.IsValid())
		{
			return;
		}
		ApplyPayloadInvoker.AddParam<int32>(5);
		ASSERT_THAT(AreEqual(26, ApplyPayloadInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Combined reflected UFUNCTION invocation should consume USTRUCT and UENUM state")));
	}

    TEST_METHOD(OriginalDelegateKeywordIsRejectedWithoutPublishing)
    {
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			delegate void FCoverageMacroSignal(int Value);

			UCLASS()
			class ACoverageMacrosDelegateActor : AActor
			{
				UPROPERTY()
				FCoverageMacroSignal Signal;
			}
			)AS"));
        ASSERT_THAT(IsTrue(CheckRemovedKeyword(*TestRunner,Source,1)));
    }

    TEST_METHOD(OriginalCombinedMacroKeywordIsRejectedWithoutPublishing)
    {
        const FString Source=ScriptClassCoverageUtils::NormalizeInlineASSource(TEXT(R"AS(
			UENUM(BlueprintType)
			enum ECoverageMacroCombinedState
			{
				Ready UMETA(DisplayName="Ready State"),
				Blocked UMETA(Hidden)
			}

			delegate void FCoverageMacroCombinedSignal(int Value);

			USTRUCT(BlueprintType)
			struct FCoverageMacroCombinedPayload
			{
				UPROPERTY()
				int Amount = 0;
			}

			UCLASS(BlueprintType, meta=(CoverageCombinedKey="CombinedValue"))
			class ACoverageMacrosCombinedActor : AActor
			{
				UPROPERTY(meta=(CoveragePropertyKey="CombinedProperty"))
				FCoverageMacroCombinedPayload Payload;

				UPROPERTY()
				ECoverageMacroCombinedState State = ECoverageMacroCombinedState::Ready;

				UPROPERTY()
				FCoverageMacroCombinedSignal Signal;

				UPROPERTY()
				int RuntimeResult = 0;

				UFUNCTION(BlueprintCallable, meta=(CoverageFunctionKey="CombinedFunction"))
				int ApplyPayload(int Bonus)
				{
					RuntimeResult = Payload.Amount + Bonus;
					if (State == ECoverageMacroCombinedState::Ready)
					{
						RuntimeResult += 1;
					}
					return RuntimeResult;
				}

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					Payload.Amount = 20;
					ApplyPayload(21);
				}
			}
			)AS"));
        ASSERT_THAT(IsTrue(CheckRemovedKeyword(*TestRunner,Source,8)));
    }
};
}
#endif
