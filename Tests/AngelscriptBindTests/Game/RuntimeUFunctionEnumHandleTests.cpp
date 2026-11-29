#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Runtime/AngelscriptRuntime.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"
#include "UObject/StructOnScope.h"
#include "UObject/SoftObjectPtr.h"
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptUFunctionEnumHandleTests
{
    struct FUFunctionEnumHandleFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-enum-handle")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction enum/handle script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionEnumHandle_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction enum/handle Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASUFunctionEnumHandle_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction enum/handle World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction enum/handle GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionEnumHandleFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    // Own initialized UE parameter storage for both value inputs and output slots.
    struct FReflectedEnumHandleCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedEnumHandleCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
        {
            if(!Test.TestNotNull(TEXT("Reflected call requires a UObject"),Target)) return;
            Function=Target->FindFunction(Name);
            if(!Test.TestNotNull(*FString::Printf(TEXT("Missing reflected function %s"),*Name.ToString()),Function)) return;
            if(Function->ParmsSize>0)
            {
                Parameters=MakeUnique<FStructOnScope>(Function);
                if(!Test.TestNotNull(TEXT("Reflected call requires initialized storage"),Parameters->GetStructMemory())) return;
            }
            for(TFieldIterator<FProperty> It(Function);It;++It)
                if(It->HasAnyPropertyFlags(CPF_Parm)&&!It->HasAnyPropertyFlags(CPF_ReturnParm)) Inputs.Add(*It);
            Inputs.Sort([](const FProperty& A,const FProperty& B){return A.GetOffset_ForUFunction()<B.GetOffset_ForUFunction();});
            Valid=true;
        }
        bool IsValid() const {return Valid;}
        void* GetParamsMemory() const {return Parameters?Parameters->GetStructMemory():nullptr;}
        bool AddParamSlot(FProperty*& Property,void*& Slot)
        {
            Property=nullptr; Slot=nullptr;
            if(!Valid||!Test.TestTrue(TEXT("Reflected parameter slot must exist"),Inputs.IsValidIndex(NextInput))) {Valid=false; return false;}
            Property=Inputs[NextInput++]; Slot=Property->ContainerPtrToValuePtr<void>(GetParamsMemory());
            if(!Test.TestNotNull(TEXT("Reflected parameter storage must exist"),Slot)) {Valid=false; return false;}
            return true;
        }
        template<typename ValueType> void AddParam(const ValueType& Value)
        {
            FProperty* Property=nullptr;void* Slot=nullptr;if(!AddParamSlot(Property,Slot))return;
            if constexpr(std::is_same_v<ValueType,bool>)
            {
                const auto* Typed=CastField<FBoolProperty>(Property);
                if(!Test.TestNotNull(TEXT("bool input requires FBoolProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else if constexpr(std::is_same_v<ValueType,TSoftObjectPtr<UObject>>)
            {
                if(!Test.TestNotNull(TEXT("Soft object input requires FSoftObjectProperty"),CastField<FSoftObjectProperty>(Property))){Valid=false;return;}
                *static_cast<FSoftObjectPtr*>(Slot)=FSoftObjectPtr(Value.ToSoftObjectPath());
            }
            else
            {
                static_assert(std::is_same_v<ValueType,TWeakObjectPtr<AActor>>,"This fixture supports actor weak references");
                const auto* Typed=CastField<FWeakObjectProperty>(Property);
                if(!Test.TestNotNull(TEXT("Weak actor input requires FWeakObjectProperty"),Typed)){Valid=false;return;}
                Typed->SetObjectPropertyValue(Slot,Value.Get());
            }
        }
        bool Call()
        {
            if(!Valid||!Test.TestEqual(TEXT("Every reflected parameter needs a slot"),NextInput,Inputs.Num())) return false;
            Target->ProcessEvent(Function,GetParamsMemory()); return true;
        }
        template<typename ReturnType> ReturnType CallAndReturn(ReturnType Fallback=ReturnType{})
        {
            if(!Call()) return Fallback;
            const auto* Return=CastField<FIntProperty>(Function->GetReturnProperty());
            if(!Test.TestNotNull(TEXT("Reflected int return property must exist"),Return)) return Fallback;
            return ReturnType(Return->GetPropertyValue_InContainer(GetParamsMemory()));
        }
    };
    UFunction* FindFunctionForTest(UClass* Class,FName Name){return Class?Class->FindFunctionByName(Name):nullptr;}
    FProperty* FindParameterForTest(UFunction* Function,FName Name){return Function?FindFProperty<FProperty>(Function,Name):nullptr;}
    template<typename PropertyType,typename ValueType>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,ValueType Expected,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),Name):nullptr;
        return Test.TestNotNull(Name,Property)&&Test.TestEqual(Message,Property->GetPropertyValue_InContainer(Object),Expected);
    }
    bool GetSoftObjectPathByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,FSoftObjectPath& Out)
    {
        const auto* Property=Object?FindFProperty<FSoftObjectProperty>(Object->GetClass(),Name):nullptr;
        if(!Test.TestNotNull(Name,Property))return false;
        Out=static_cast<const FSoftObjectPtr*>(Property->ContainerPtrToValuePtr<void>(Object))->ToSoftObjectPath();return true;
    }
    bool GetSoftClassPathByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,FSoftObjectPath& Out)
    {
        const auto* Property=Object?FindFProperty<FSoftClassProperty>(Object->GetClass(),Name):nullptr;
        if(!Test.TestNotNull(Name,Property))return false;
        Out=static_cast<const FSoftObjectPtr*>(Property->ContainerPtrToValuePtr<void>(Object))->ToSoftObjectPath();return true;
    }
    bool GetWeakObjectByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,UObject*& Out)
    {
        const auto* Property=Object?FindFProperty<FWeakObjectProperty>(Object->GetClass(),Name):nullptr;
        if(!Test.TestNotNull(Name,Property))return false;
        Out=Property->GetObjectPropertyValue_InContainer(Object);return true;
    }
struct FBindFixture_RuntimeUFunctionEnumHandleTests_UFunctionEnumHandle_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using UFunctionEnumHandle = FBindFixture_RuntimeUFunctionEnumHandleTests_UFunctionEnumHandle_0;

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::EnumParameterReturnAndContainerMatrix.
    void EnumParameterReturnAndContainerMatrix()
    {
        const FString ScriptSource=TEXT(R"AS(
			UENUM(BlueprintType)
			enum ECoverageUFunctionState
			{
				UFunctionStateIdle = 0,
				UFunctionStateReady = 4,
				UFunctionStateArmed = 10,
				UFunctionStateFired = 28
			}

			UCLASS()
			class ACoverageUFunctionEnumActor : AActor
			{
				UPROPERTY()
				ECoverageUFunctionState LastState = ECoverageUFunctionState::UFunctionStateIdle;

				UPROPERTY()
				int LastScore = 0;

				UFUNCTION(BlueprintCallable, Category="Coverage|Enum")
				int EvaluateEnumMatrix(ECoverageUFunctionState State, const TArray<ECoverageUFunctionState>&in States)
				{
					LastState = State;

					int Score = int(State);
					for (int Index = 0; Index < States.Num(); ++Index)
					{
						Score += int(States[Index]);
					}

					LastScore = Score;
					return Score;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Enum")
				ECoverageUFunctionState ReturnState(bool bUseFired)
				{
					return bUseFired ? ECoverageUFunctionState::UFunctionStateFired : ECoverageUFunctionState::UFunctionStateReady;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Enum")
				TArray<ECoverageUFunctionState> ReturnStateArray()
				{
					TArray<ECoverageUFunctionState> States;
					States.Add(ECoverageUFunctionState::UFunctionStateReady);
					States.Add(ECoverageUFunctionState::UFunctionStateFired);
					return States;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Enum")
				TMap<ECoverageUFunctionState, int> ReturnStateMap()
				{
					TMap<ECoverageUFunctionState, int> Scores;
					Scores.Add(ECoverageUFunctionState::UFunctionStateArmed, 14);
					Scores.Add(ECoverageUFunctionState::UFunctionStateFired, 28);
					return Scores;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Enum")
				TSet<ECoverageUFunctionState> ReturnStateSet()
				{
					TSet<ECoverageUFunctionState> States;
					States.Add(ECoverageUFunctionState::UFunctionStateReady);
					States.Add(ECoverageUFunctionState::UFunctionStateFired);
					return States;
				}
			}
			)AS");
        FUFunctionEnumHandleFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionEnumParameterReturn.as"),TEXT("ACoverageUFunctionEnumActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionEnumActor")):nullptr;

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("enum UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* EvaluateEnumMatrix = FindFunctionForTest(ScriptClass, TEXT("EvaluateEnumMatrix"));
		UFunction* ReturnState = FindFunctionForTest(ScriptClass, TEXT("ReturnState"));
		UFunction* ReturnStateArray = FindFunctionForTest(ScriptClass, TEXT("ReturnStateArray"));
		UFunction* ReturnStateMap = FindFunctionForTest(ScriptClass, TEXT("ReturnStateMap"));
		UFunction* ReturnStateSet = FindFunctionForTest(ScriptClass, TEXT("ReturnStateSet"));
		ASSERT_THAT(IsNotNull(EvaluateEnumMatrix, TEXT("enum matrix UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnState, TEXT("enum return UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnStateArray, TEXT("TArray<UENUM> return UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnStateMap, TEXT("TMap<UENUM,int> return UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnStateSet, TEXT("TSet<UENUM> return UFUNCTION should be generated")));
		if (EvaluateEnumMatrix == nullptr || ReturnState == nullptr || ReturnStateArray == nullptr || ReturnStateMap == nullptr || ReturnStateSet == nullptr)
		{
			return;
		}

		FEnumProperty* StateParam = CastField<FEnumProperty>(FindParameterForTest(EvaluateEnumMatrix, TEXT("State")));
		FArrayProperty* StatesParam = CastField<FArrayProperty>(FindParameterForTest(EvaluateEnumMatrix, TEXT("States")));
		FIntProperty* ScoreReturn = CastField<FIntProperty>(FindParameterForTest(EvaluateEnumMatrix, TEXT("ReturnValue")));
		FEnumProperty* StateReturn = CastField<FEnumProperty>(FindParameterForTest(ReturnState, TEXT("ReturnValue")));
		FArrayProperty* ArrayReturn = CastField<FArrayProperty>(FindParameterForTest(ReturnStateArray, TEXT("ReturnValue")));
		FMapProperty* MapReturn = CastField<FMapProperty>(FindParameterForTest(ReturnStateMap, TEXT("ReturnValue")));
		FSetProperty* SetReturn = CastField<FSetProperty>(FindParameterForTest(ReturnStateSet, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(StateParam, TEXT("UENUM parameter should reflect as FEnumProperty")));
		ASSERT_THAT(IsNotNull(StatesParam, TEXT("TArray<UENUM> parameter should reflect as FArrayProperty")));
		ASSERT_THAT(IsNotNull(ScoreReturn, TEXT("enum matrix return should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(StateReturn, TEXT("UENUM return should reflect as FEnumProperty")));
		ASSERT_THAT(IsNotNull(ArrayReturn, TEXT("TArray<UENUM> return should reflect as FArrayProperty")));
		ASSERT_THAT(IsNotNull(MapReturn, TEXT("TMap<UENUM,int> return should reflect as FMapProperty")));
		ASSERT_THAT(IsNotNull(SetReturn, TEXT("TSet<UENUM> return should reflect as FSetProperty")));
		if (StateParam == nullptr || StatesParam == nullptr || ScoreReturn == nullptr || StateReturn == nullptr
			|| ArrayReturn == nullptr || MapReturn == nullptr || SetReturn == nullptr)
		{
			return;
		}

		FEnumProperty* StatesInner = CastField<FEnumProperty>(StatesParam->Inner);
		FEnumProperty* ArrayInner = CastField<FEnumProperty>(ArrayReturn->Inner);
		FEnumProperty* MapKey = CastField<FEnumProperty>(MapReturn->KeyProp);
		FIntProperty* MapValue = CastField<FIntProperty>(MapReturn->ValueProp);
		FEnumProperty* SetElement = CastField<FEnumProperty>(SetReturn->ElementProp);
		ASSERT_THAT(IsNotNull(StatesInner, TEXT("TArray<UENUM> parameter inner should be FEnumProperty")));
		ASSERT_THAT(IsNotNull(ArrayInner, TEXT("TArray<UENUM> return inner should be FEnumProperty")));
		ASSERT_THAT(IsNotNull(MapKey, TEXT("TMap<UENUM,int> return key should be FEnumProperty")));
		ASSERT_THAT(IsNotNull(MapValue, TEXT("TMap<UENUM,int> return value should be FIntProperty")));
		ASSERT_THAT(IsNotNull(SetElement, TEXT("TSet<UENUM> return element should be FEnumProperty")));
		if (StatesInner == nullptr || ArrayInner == nullptr || MapKey == nullptr || MapValue == nullptr || SetElement == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(StateParam->GetEnum(), StatesInner->GetEnum(),
			TEXT("UENUM scalar and array parameter should reference the same generated enum")));
		ASSERT_THAT(AreEqual(StateParam->GetEnum(), StateReturn->GetEnum(),
			TEXT("UENUM return should reference the same generated enum")));
		ASSERT_THAT(AreEqual(StateParam->GetEnum(), MapKey->GetEnum(),
			TEXT("TMap<UENUM,int> key should reference the same generated enum")));
		ASSERT_THAT(IsTrue(StatesParam->HasAllPropertyFlags(CPF_ConstParm | CPF_OutParm | CPF_ReferenceParm),
			TEXT("const TArray<UENUM> &in should carry const/out/reference flags")));
		ASSERT_THAT(IsTrue(ArrayReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("TArray<UENUM> return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(MapReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("TMap<UENUM,int> return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(SetReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("TSet<UENUM> return should carry CPF_ReturnParm")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("enum UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedEnumHandleCall EvaluateInvoker(*TestRunner, Actor, TEXT("EvaluateEnumMatrix"));
		ASSERT_THAT(IsTrue(EvaluateInvoker.IsValid(), TEXT("EvaluateEnumMatrix should be invokable")));
		if (!EvaluateInvoker.IsValid())
		{
			return;
		}

		FProperty* ParamProperty = nullptr;
		void* ParamSlot = nullptr;
		ASSERT_THAT(IsTrue(EvaluateInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("EvaluateEnumMatrix should expose scalar enum slot")));
		FEnumProperty* RuntimeStateParam = CastField<FEnumProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(RuntimeStateParam, TEXT("scalar enum slot should be FEnumProperty")));
		if (ParamSlot == nullptr || RuntimeStateParam == nullptr)
		{
			return;
		}
		RuntimeStateParam->GetUnderlyingProperty()->SetIntPropertyValue(ParamSlot, static_cast<int64>(4));

		ASSERT_THAT(IsTrue(EvaluateInvoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("EvaluateEnumMatrix should expose array enum slot")));
		FArrayProperty* RuntimeStatesParam = CastField<FArrayProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(RuntimeStatesParam, TEXT("array enum slot should be FArrayProperty")));
		if (ParamSlot == nullptr || RuntimeStatesParam == nullptr)
		{
			return;
		}
		FEnumProperty* RuntimeStatesInner = CastField<FEnumProperty>(RuntimeStatesParam->Inner);
		ASSERT_THAT(IsNotNull(RuntimeStatesInner, TEXT("array enum slot inner should be FEnumProperty")));
		if (RuntimeStatesInner == nullptr)
		{
			return;
		}
		FScriptArrayHelper RuntimeStatesHelper(RuntimeStatesParam, ParamSlot);
		const int32 FirstIndex = RuntimeStatesHelper.AddValue();
		RuntimeStatesInner->GetUnderlyingProperty()->SetIntPropertyValue(RuntimeStatesHelper.GetRawPtr(FirstIndex), static_cast<int64>(10));
		const int32 SecondIndex = RuntimeStatesHelper.AddValue();
		RuntimeStatesInner->GetUnderlyingProperty()->SetIntPropertyValue(RuntimeStatesHelper.GetRawPtr(SecondIndex), static_cast<int64>(28));
		ASSERT_THAT(AreEqual(42, EvaluateInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("UENUM scalar plus TArray<UENUM> parameter should execute through reflection")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastScore"), 42,
			TEXT("UENUM UFUNCTION call should update reflected score"))));

		FReflectedEnumHandleCall ReturnStateInvoker(*TestRunner, Actor, TEXT("ReturnState"));
		ASSERT_THAT(IsTrue(ReturnStateInvoker.IsValid(), TEXT("ReturnState should be invokable")));
		if (!ReturnStateInvoker.IsValid())
		{
			return;
		}
		ReturnStateInvoker.AddParam<bool>(true);
		ASSERT_THAT(IsTrue(ReturnStateInvoker.Call(), TEXT("ReturnState should execute")));
		const void* StateReturnSlot = StateReturn->ContainerPtrToValuePtr<void>(ReturnStateInvoker.GetParamsMemory());
		ASSERT_THAT(AreEqual(28LL, StateReturn->GetUnderlyingProperty()->GetSignedIntPropertyValue(StateReturnSlot),
			TEXT("UENUM return should preserve the selected enumerator")));

		FReflectedEnumHandleCall ReturnArrayInvoker(*TestRunner, Actor, TEXT("ReturnStateArray"));
		ASSERT_THAT(IsTrue(ReturnArrayInvoker.IsValid(), TEXT("ReturnStateArray should be invokable")));
		if (!ReturnArrayInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ReturnArrayInvoker.Call(), TEXT("ReturnStateArray should execute")));
		void* ReturnSlot = ArrayReturn->ContainerPtrToValuePtr<void>(ReturnArrayInvoker.GetParamsMemory());
		FScriptArrayHelper ReturnArrayHelper(ArrayReturn, ReturnSlot);
		ASSERT_THAT(AreEqual(2, ReturnArrayHelper.Num(), TEXT("TArray<UENUM> return should contain two entries")));
		if (ReturnArrayHelper.Num() < 2)
		{
			return;
		}
		const int64 ReturnedArrayScore =
			ArrayInner->GetUnderlyingProperty()->GetSignedIntPropertyValue(ReturnArrayHelper.GetRawPtr(0))
			+ ArrayInner->GetUnderlyingProperty()->GetSignedIntPropertyValue(ReturnArrayHelper.GetRawPtr(1));
		ASSERT_THAT(AreEqual(32LL, ReturnedArrayScore,
			TEXT("TArray<UENUM> return should preserve enum element values")));

		FReflectedEnumHandleCall ReturnMapInvoker(*TestRunner, Actor, TEXT("ReturnStateMap"));
		ASSERT_THAT(IsTrue(ReturnMapInvoker.IsValid(), TEXT("ReturnStateMap should be invokable")));
		if (!ReturnMapInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ReturnMapInvoker.Call(), TEXT("ReturnStateMap should execute")));
		ReturnSlot = MapReturn->ContainerPtrToValuePtr<void>(ReturnMapInvoker.GetParamsMemory());
		FScriptMapHelper ReturnMapHelper(MapReturn, ReturnSlot);
		ASSERT_THAT(AreEqual(2, ReturnMapHelper.Num(), TEXT("TMap<UENUM,int> return should contain two entries")));
		bool bFoundFiredScore = false;
		for (int32 SparseIndex = 0; SparseIndex < ReturnMapHelper.GetMaxIndex(); ++SparseIndex)
		{
			if (!ReturnMapHelper.IsValidIndex(SparseIndex))
			{
				continue;
			}

			const int64 KeyValue = MapKey->GetUnderlyingProperty()->GetSignedIntPropertyValue(ReturnMapHelper.GetKeyPtr(SparseIndex));
			const int32 Value = MapValue->GetPropertyValue(ReturnMapHelper.GetValuePtr(SparseIndex));
			bFoundFiredScore |= KeyValue == 28 && Value == 28;
		}
		ASSERT_THAT(IsTrue(bFoundFiredScore,
			TEXT("TMap<UENUM,int> return should preserve enum keys and int values")));

		FReflectedEnumHandleCall ReturnSetInvoker(*TestRunner, Actor, TEXT("ReturnStateSet"));
		ASSERT_THAT(IsTrue(ReturnSetInvoker.IsValid(), TEXT("ReturnStateSet should be invokable")));
		if (!ReturnSetInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ReturnSetInvoker.Call(), TEXT("ReturnStateSet should execute")));
		ReturnSlot = SetReturn->ContainerPtrToValuePtr<void>(ReturnSetInvoker.GetParamsMemory());
		FScriptSetHelper ReturnSetHelper(SetReturn, ReturnSlot);
		ASSERT_THAT(AreEqual(2, ReturnSetHelper.Num(), TEXT("TSet<UENUM> return should contain two entries")));
		bool bFoundReady = false;
		bool bFoundFired = false;
		for (int32 SparseIndex = 0; SparseIndex < ReturnSetHelper.GetMaxIndex(); ++SparseIndex)
		{
			if (!ReturnSetHelper.IsValidIndex(SparseIndex))
			{
				continue;
			}

			const int64 ElementValue = SetElement->GetUnderlyingProperty()->GetSignedIntPropertyValue(ReturnSetHelper.GetElementPtr(SparseIndex));
			bFoundReady |= ElementValue == 4;
			bFoundFired |= ElementValue == 28;
		}
		ASSERT_THAT(IsTrue(bFoundReady && bFoundFired,
			TEXT("TSet<UENUM> return should preserve enum element values")));
	}

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::HandleParameterAndReturnReflectionMatrix.
    void HandleParameterAndReturnReflectionMatrix()
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionHandleActor : AActor
			{
				UPROPERTY()
				TSoftObjectPtr<UObject> LastSoftObject;

				UPROPERTY()
				TSoftClassPtr<AActor> LastSoftClass;

				UPROPERTY()
				TWeakObjectPtr<AActor> LastWeakActor;

				UPROPERTY()
				bool bWeakWasValid = false;

				UFUNCTION(BlueprintCallable, Category="Coverage|Handles")
				int AcceptHandleMatrix(TSoftObjectPtr<UObject> SoftObject, TSoftClassPtr<AActor> SoftClass, TWeakObjectPtr<AActor> WeakActor)
				{
					LastSoftObject = SoftObject;
					LastSoftClass = SoftClass;
					LastWeakActor = WeakActor;
					bWeakWasValid = WeakActor.IsValid() && WeakActor.Get() == this;

					int Score = 0;
					if (SoftObject.ToString().Contains("DefaultTexture"))
					{
						Score += 1;
					}
					if (SoftClass.ToString().Contains("Actor"))
					{
						Score += 2;
					}
					if (bWeakWasValid)
					{
						Score += 4;
					}
					return Score;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Handles")
				TSoftObjectPtr<UObject> ReturnSoftObject()
				{
					return TSoftObjectPtr<UObject>(FSoftObjectPath("/Engine/EngineResources/DefaultTexture.DefaultTexture"));
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Handles")
				TSoftClassPtr<AActor> ReturnSoftClass()
				{
					return TSoftClassPtr<AActor>(FSoftObjectPath("/Script/Engine.Actor"));
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Handles")
				TWeakObjectPtr<AActor> ReturnWeakSelf()
				{
					return this;
				}
			}
			)AS");
        FUFunctionEnumHandleFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionHandleParameterReturn.as"),TEXT("ACoverageUFunctionHandleActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionHandleActor")):nullptr;

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("handle UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* AcceptHandleMatrix = FindFunctionForTest(ScriptClass, TEXT("AcceptHandleMatrix"));
		UFunction* ReturnSoftObject = FindFunctionForTest(ScriptClass, TEXT("ReturnSoftObject"));
		UFunction* ReturnSoftClass = FindFunctionForTest(ScriptClass, TEXT("ReturnSoftClass"));
		UFunction* ReturnWeakSelf = FindFunctionForTest(ScriptClass, TEXT("ReturnWeakSelf"));
		ASSERT_THAT(IsNotNull(AcceptHandleMatrix, TEXT("handle matrix UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnSoftObject, TEXT("TSoftObjectPtr return UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnSoftClass, TEXT("TSoftClassPtr return UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnWeakSelf, TEXT("TWeakObjectPtr return UFUNCTION should be generated")));
		if (AcceptHandleMatrix == nullptr || ReturnSoftObject == nullptr || ReturnSoftClass == nullptr || ReturnWeakSelf == nullptr)
		{
			return;
		}

		FSoftObjectProperty* SoftObjectParam = CastField<FSoftObjectProperty>(FindParameterForTest(AcceptHandleMatrix, TEXT("SoftObject")));
		FSoftClassProperty* SoftClassParam = CastField<FSoftClassProperty>(FindParameterForTest(AcceptHandleMatrix, TEXT("SoftClass")));
		FWeakObjectProperty* WeakActorParam = CastField<FWeakObjectProperty>(FindParameterForTest(AcceptHandleMatrix, TEXT("WeakActor")));
		FIntProperty* ScoreReturn = CastField<FIntProperty>(FindParameterForTest(AcceptHandleMatrix, TEXT("ReturnValue")));
		FSoftObjectProperty* SoftObjectReturn = CastField<FSoftObjectProperty>(FindParameterForTest(ReturnSoftObject, TEXT("ReturnValue")));
		FSoftClassProperty* SoftClassReturn = CastField<FSoftClassProperty>(FindParameterForTest(ReturnSoftClass, TEXT("ReturnValue")));
		FWeakObjectProperty* WeakSelfReturn = CastField<FWeakObjectProperty>(FindParameterForTest(ReturnWeakSelf, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(SoftObjectParam, TEXT("TSoftObjectPtr<UObject> parameter should reflect as FSoftObjectProperty")));
		ASSERT_THAT(IsNotNull(SoftClassParam, TEXT("TSoftClassPtr<AActor> parameter should reflect as FSoftClassProperty")));
		ASSERT_THAT(IsNotNull(WeakActorParam, TEXT("TWeakObjectPtr<AActor> parameter should reflect as FWeakObjectProperty")));
		ASSERT_THAT(IsNotNull(ScoreReturn, TEXT("handle matrix return should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(SoftObjectReturn, TEXT("TSoftObjectPtr<UObject> return should reflect as FSoftObjectProperty")));
		ASSERT_THAT(IsNotNull(SoftClassReturn, TEXT("TSoftClassPtr<AActor> return should reflect as FSoftClassProperty")));
		ASSERT_THAT(IsNotNull(WeakSelfReturn, TEXT("TWeakObjectPtr<AActor> return should reflect as FWeakObjectProperty")));
		if (SoftObjectParam == nullptr || SoftClassParam == nullptr || WeakActorParam == nullptr || ScoreReturn == nullptr
			|| SoftObjectReturn == nullptr || SoftClassReturn == nullptr || WeakSelfReturn == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(UObject::StaticClass(), SoftObjectParam->PropertyClass.Get(),
			TEXT("TSoftObjectPtr<UObject> parameter should preserve UObject class")));
		ASSERT_THAT(AreEqual(AActor::StaticClass(), SoftClassParam->MetaClass.Get(),
			TEXT("TSoftClassPtr<AActor> parameter should preserve AActor meta class")));
		ASSERT_THAT(AreEqual(AActor::StaticClass(), WeakActorParam->PropertyClass.Get(),
			TEXT("TWeakObjectPtr<AActor> parameter should preserve AActor class")));
		ASSERT_THAT(IsTrue(SoftObjectReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("TSoftObjectPtr<UObject> return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(SoftClassReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("TSoftClassPtr<AActor> return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(WeakSelfReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("TWeakObjectPtr<AActor> return should carry CPF_ReturnParm")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("handle UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		const FSoftObjectPath ExpectedSoftObjectPath(TEXT("/Engine/EngineResources/DefaultTexture.DefaultTexture"));
		const FSoftObjectPath ExpectedSoftClassPath(TEXT("/Script/Engine.Actor"));
		FReflectedEnumHandleCall AcceptInvoker(*TestRunner, Actor, TEXT("AcceptHandleMatrix"));
		ASSERT_THAT(IsTrue(AcceptInvoker.IsValid(), TEXT("AcceptHandleMatrix should be invokable")));
		if (!AcceptInvoker.IsValid())
		{
			return;
		}
		AcceptInvoker.AddParam<TSoftObjectPtr<UObject>>(TSoftObjectPtr<UObject>(ExpectedSoftObjectPath));
		FProperty* HandleParamProperty = nullptr;
		void* HandleParamSlot = nullptr;
		ASSERT_THAT(IsTrue(AcceptInvoker.AddParamSlot(HandleParamProperty, HandleParamSlot),
			TEXT("AcceptHandleMatrix should expose TSoftClassPtr parameter slot")));
		FSoftClassProperty* RuntimeSoftClassParam = CastField<FSoftClassProperty>(HandleParamProperty);
		ASSERT_THAT(IsNotNull(RuntimeSoftClassParam, TEXT("runtime TSoftClassPtr slot should be FSoftClassProperty")));
		if (HandleParamSlot == nullptr || RuntimeSoftClassParam == nullptr)
		{
			return;
		}
		*static_cast<FSoftObjectPtr*>(HandleParamSlot) = FSoftObjectPtr(ExpectedSoftClassPath);
		AcceptInvoker.AddParam<TWeakObjectPtr<AActor>>(TWeakObjectPtr<AActor>(Actor));
		ASSERT_THAT(AreEqual(7, AcceptInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("handle UFUNCTION should consume soft object, soft class, and weak object parameters")));

		FSoftObjectPath ActualSoftObjectPath;
		ASSERT_THAT(IsTrue(GetSoftObjectPathByPath(*TestRunner, Actor, TEXT("LastSoftObject"), ActualSoftObjectPath),
			TEXT("LastSoftObject should be readable after handle call")));
		ASSERT_THAT(AreEqual(ExpectedSoftObjectPath, ActualSoftObjectPath,
			TEXT("TSoftObjectPtr parameter should round-trip into script state")));
		FSoftObjectPath ActualSoftClassPath;
		ASSERT_THAT(IsTrue(GetSoftClassPathByPath(*TestRunner, Actor, TEXT("LastSoftClass"), ActualSoftClassPath),
			TEXT("LastSoftClass should be readable after handle call")));
		ASSERT_THAT(AreEqual(ExpectedSoftClassPath, ActualSoftClassPath,
			TEXT("TSoftClassPtr parameter should round-trip into script state")));
		UObject* LastWeakObject = nullptr;
		ASSERT_THAT(IsTrue(GetWeakObjectByPath(*TestRunner, Actor, TEXT("LastWeakActor"), LastWeakObject),
			TEXT("LastWeakActor should be readable after handle call")));
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), LastWeakObject,
			TEXT("TWeakObjectPtr parameter should resolve back to the actor")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bWeakWasValid"), true,
			TEXT("TWeakObjectPtr parameter should be valid inside script execution"))));

		FReflectedEnumHandleCall ReturnSoftObjectInvoker(*TestRunner, Actor, TEXT("ReturnSoftObject"));
		ASSERT_THAT(IsTrue(ReturnSoftObjectInvoker.IsValid(), TEXT("ReturnSoftObject should be invokable")));
		if (!ReturnSoftObjectInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ReturnSoftObjectInvoker.Call(), TEXT("ReturnSoftObject should execute")));
		const FSoftObjectPtr* SoftObjectReturnValue = static_cast<const FSoftObjectPtr*>(SoftObjectReturn->ContainerPtrToValuePtr<void>(ReturnSoftObjectInvoker.GetParamsMemory()));
		ASSERT_THAT(IsNotNull(SoftObjectReturnValue, TEXT("TSoftObjectPtr return slot should be readable")));
		if (SoftObjectReturnValue == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(ExpectedSoftObjectPath, SoftObjectReturnValue->ToSoftObjectPath(),
			TEXT("TSoftObjectPtr return should preserve its soft object path")));

		FReflectedEnumHandleCall ReturnSoftClassInvoker(*TestRunner, Actor, TEXT("ReturnSoftClass"));
		ASSERT_THAT(IsTrue(ReturnSoftClassInvoker.IsValid(), TEXT("ReturnSoftClass should be invokable")));
		if (!ReturnSoftClassInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ReturnSoftClassInvoker.Call(), TEXT("ReturnSoftClass should execute")));
		const FSoftObjectPtr* SoftClassReturnValue = static_cast<const FSoftObjectPtr*>(SoftClassReturn->ContainerPtrToValuePtr<void>(ReturnSoftClassInvoker.GetParamsMemory()));
		ASSERT_THAT(IsNotNull(SoftClassReturnValue, TEXT("TSoftClassPtr return slot should be readable")));
		if (SoftClassReturnValue == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(ExpectedSoftClassPath, SoftClassReturnValue->ToSoftObjectPath(),
			TEXT("TSoftClassPtr return should preserve its soft class path")));

		FReflectedEnumHandleCall ReturnWeakInvoker(*TestRunner, Actor, TEXT("ReturnWeakSelf"));
		ASSERT_THAT(IsTrue(ReturnWeakInvoker.IsValid(), TEXT("ReturnWeakSelf should be invokable")));
		if (!ReturnWeakInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(ReturnWeakInvoker.Call(), TEXT("ReturnWeakSelf should execute")));
		const void* WeakReturnSlot = WeakSelfReturn->ContainerPtrToValuePtr<void>(ReturnWeakInvoker.GetParamsMemory());
		ASSERT_THAT(AreEqual(static_cast<UObject*>(Actor), WeakSelfReturn->GetObjectPropertyValue(WeakReturnSlot),
			TEXT("TWeakObjectPtr return should resolve back to the actor")));
	}
};

TEST_CASE("AngelscriptBind.Game.UFunctionEnumHandle.EnumParameterReturnAndContainerMatrix", "[Game][UFunctionEnumHandle]")
{
	FBindFixture_RuntimeUFunctionEnumHandleTests_UFunctionEnumHandle_0 FixtureInstance;
	FixtureInstance.EnumParameterReturnAndContainerMatrix();
}
TEST_CASE("AngelscriptBind.Game.UFunctionEnumHandle.HandleParameterAndReturnReflectionMatrix", "[Game][UFunctionEnumHandle]")
{
	FBindFixture_RuntimeUFunctionEnumHandleTests_UFunctionEnumHandle_0 FixtureInstance;
	FixtureInstance.HandleParameterAndReturnReflectionMatrix();
}

}
#endif
