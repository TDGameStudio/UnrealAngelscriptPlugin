#include "CQTest.h"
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
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptUFunctionBlueprintEventTests
{
    struct FUFunctionBlueprintEventFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-blueprint-event")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction BlueprintEvent script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionBlueprintEvents_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction BlueprintEvent Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASUFunctionBlueprintEvents_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction BlueprintEvent World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction BlueprintEvent GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionBlueprintEventFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    // Own initialized UE parameter storage for both value inputs and output slots.
    struct FReflectedBlueprintEventCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedBlueprintEventCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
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
            FProperty* Property=nullptr; void* Slot=nullptr;
            if(!AddParamSlot(Property,Slot)) return;
            if constexpr(std::is_same_v<ValueType,FString>)
            {
                const auto* String=CastField<FStrProperty>(Property);
                if(!Test.TestNotNull(TEXT("FString input must use FStrProperty"),String)) {Valid=false; return;}
                String->SetPropertyValue(Slot,Value);
            }
            else
            {
                static_assert(std::is_same_v<ValueType,int32>,"This fixture accepts only int32 and FString inputs");
                const auto* Integer=CastField<FIntProperty>(Property);
                if(!Test.TestNotNull(TEXT("int32 input must use FIntProperty"),Integer)) {Valid=false; return;}
                Integer->SetPropertyValue(Slot,Value);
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
    TArray<FProperty*> GetOrderedParameters(UFunction* Function)
    {
        TArray<FProperty*> Parameters;
        if(Function)
            for(TFieldIterator<FProperty> It(Function);It;++It)
                if(It->HasAnyPropertyFlags(CPF_Parm)&&!It->HasAnyPropertyFlags(CPF_ReturnParm)) Parameters.Add(*It);
        Parameters.Sort([](const FProperty& A,const FProperty& B){return A.GetOffset_ForUFunction()<B.GetOffset_ForUFunction();});
        return Parameters;
    }
    FString GetParameterDisplayName(const FProperty* Parameter){return Parameter?Parameter->GetMetaData(TEXT("DisplayName")):FString();}
    template<typename PropertyType,typename ValueType>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,ValueType Expected,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),Name):nullptr;
        return Test.TestNotNull(Name,Property)&&Test.TestEqual(Message,Property->GetPropertyValue_InContainer(Object),Expected);
    }
    FProperty* FindParameterForTest(UFunction* Function,FName Name){return Function?FindFProperty<FProperty>(Function,Name):nullptr;}
    bool HasAllFunctionFlags(const UFunction* Function,EFunctionFlags Flags){return Function&&Function->HasAllFunctionFlags(Flags);}
    bool ReadIntProperty(FAutomationTestBase& Test,UObject* Object,FName Name,int32& Out)
    {
        const auto* Property=Object?FindFProperty<FIntProperty>(Object->GetClass(),Name):nullptr;
        if(!Test.TestNotNull(*Name.ToString(),Property))return false;
        Out=Property->GetPropertyValue_InContainer(Object);return true;
    }
TEST_CLASS_WITH_FLAGS(UFunctionBlueprintEvent,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::BlueprintEventReflectsAndInvokesImplementation.
    TEST_METHOD(BlueprintEventReflectsAndInvokesImplementation)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionEventActor : AActor
			{
				UPROPERTY()
				int EventCallCount = 0;

				UPROPERTY()
				int LastInputValue = 0;

				UFUNCTION(BlueprintEvent, Category="Coverage|Events", meta=(DisplayName="Compute Event Value"))
				int ComputeEventValue(int Value)
				{
					EventCallCount += 1;
					LastInputValue = Value;
					return Value + 17;
				}

				UFUNCTION()
				int CallEventFromScript(int Value)
				{
					return ComputeEventValue(Value);
				}
			}
			)AS");
        FUFunctionBlueprintEventFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionBlueprintEvent.as"),TEXT("ACoverageUFunctionEventActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Actor->GetClass():nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("BlueprintEvent actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* EventFunction = FindFunctionForTest(ScriptClass, TEXT("ComputeEventValue"));
		UFunction* CallerFunction = FindFunctionForTest(ScriptClass, TEXT("CallEventFromScript"));
		ASSERT_THAT(IsNotNull(EventFunction, TEXT("BlueprintEvent function should be generated")));
		ASSERT_THAT(IsNotNull(CallerFunction, TEXT("BlueprintEvent caller should be generated")));
		if (EventFunction == nullptr || CallerFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(EventFunction->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("BlueprintEvent should set FUNC_BlueprintEvent")));
		ASSERT_THAT(IsFalse(EventFunction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("Plain BlueprintEvent should not imply BlueprintCallable")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|Events")), EventFunction->GetMetaData(TEXT("Category")),
			TEXT("BlueprintEvent Category metadata should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("Compute Event Value")), EventFunction->GetMetaData(TEXT("DisplayName")),
			TEXT("BlueprintEvent DisplayName metadata should be preserved")));
		ASSERT_THAT(IsNotNull(FindParameterForTest(EventFunction, TEXT("Value")),
			TEXT("BlueprintEvent should expose its input parameter")));
		ASSERT_THAT(IsNotNull(FindParameterForTest(EventFunction, TEXT("ReturnValue")),
			TEXT("BlueprintEvent should expose its return parameter")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("BlueprintEvent actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedBlueprintEventCall EventInvoker(*TestRunner, Actor, TEXT("ComputeEventValue"));
		ASSERT_THAT(IsTrue(EventInvoker.IsValid(), TEXT("BlueprintEvent should be invokable through reflection")));
		if (!EventInvoker.IsValid())
		{
			return;
		}
		EventInvoker.AddParam<int32>(25);
		ASSERT_THAT(AreEqual(42, EventInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("BlueprintEvent reflected invocation should route to script implementation")));

		int32 EventCallCount = 0;
		int32 LastInputValue = 0;
		ASSERT_THAT(IsTrue(ReadIntProperty(*TestRunner, Actor, TEXT("EventCallCount"), EventCallCount),
			TEXT("EventCallCount property should be readable after reflected invocation")));
		ASSERT_THAT(IsTrue(ReadIntProperty(*TestRunner, Actor, TEXT("LastInputValue"), LastInputValue),
			TEXT("LastInputValue property should be readable after reflected invocation")));
		ASSERT_THAT(AreEqual(1, EventCallCount, TEXT("BlueprintEvent reflected invocation should execute once")));
		ASSERT_THAT(AreEqual(25, LastInputValue, TEXT("BlueprintEvent reflected invocation should pass the input value")));

		FReflectedBlueprintEventCall CallerInvoker(*TestRunner, Actor, TEXT("CallEventFromScript"));
		ASSERT_THAT(IsTrue(CallerInvoker.IsValid(), TEXT("CallEventFromScript should be invokable through reflection")));
		if (!CallerInvoker.IsValid())
		{
			return;
		}
		CallerInvoker.AddParam<int32>(5);
		ASSERT_THAT(AreEqual(22, CallerInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Script call site should route through the generated BlueprintEvent wrapper")));
		ASSERT_THAT(IsTrue(ReadIntProperty(*TestRunner, Actor, TEXT("EventCallCount"), EventCallCount),
			TEXT("EventCallCount property should be readable after script invocation")));
		ASSERT_THAT(IsTrue(ReadIntProperty(*TestRunner, Actor, TEXT("LastInputValue"), LastInputValue),
			TEXT("LastInputValue property should be readable after script invocation")));
		ASSERT_THAT(AreEqual(2, EventCallCount, TEXT("BlueprintEvent script invocation should execute a second time")));
		ASSERT_THAT(AreEqual(5, LastInputValue, TEXT("BlueprintEvent script invocation should pass the input value")));
	}
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::BlueprintEventCallablePureAndOutParameterMatrix.
    TEST_METHOD(BlueprintEventCallablePureAndOutParameterMatrix)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionEventCombinationActor : AActor
			{
				UPROPERTY()
				int PlainEventCalls = 0;

				UPROPERTY()
				int CallableEventCalls = 0;

				UPROPERTY()
				int OutEventCalls = 0;

				UFUNCTION(BlueprintEvent, Category="Coverage|EventCombos")
				void PlainEvent()
				{
					PlainEventCalls += 1;
				}

				UFUNCTION(BlueprintEvent, BlueprintCallable, Category="Coverage|EventCombos", meta=(DisplayName="Callable Event", Keywords="event callable"))
				int CallableEvent(int Value)
				{
					CallableEventCalls += 1;
					return Value + 10;
				}

				UFUNCTION(BlueprintEvent, BlueprintPure, Category="Coverage|EventCombos", meta=(CompactNodeTitle="PEV"))
				int PureConstEvent(int Value) const
				{
					return Value + 20;
				}

				UFUNCTION(BlueprintEvent, BlueprintCallable, Category="Coverage|EventCombos", meta=(AdvancedDisplay="Label"))
				int OutEvent(int Value, FString Label, int&out OutValue)
				{
					OutEventCalls += 1;
					OutValue = Value + Label.Len();
					return OutValue + 5;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|EventCombos")
				int DispatchEventCombinationMatrix()
				{
					PlainEvent();
					int Score = CallableEvent(12);
					Score += PureConstEvent(10);
					int OutValue = 0;
					Score += OutEvent(30, "Seven!!", OutValue);
					return Score + OutValue;
				}
			}
			)AS");
        FUFunctionBlueprintEventFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionBlueprintEventCombinationMatrix.as"),TEXT("ACoverageUFunctionEventCombinationActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Actor->GetClass():nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("BlueprintEvent combination actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* PlainEvent = FindFunctionForTest(ScriptClass, TEXT("PlainEvent"));
		UFunction* CallableEvent = FindFunctionForTest(ScriptClass, TEXT("CallableEvent"));
		UFunction* PureConstEvent = FindFunctionForTest(ScriptClass, TEXT("PureConstEvent"));
		UFunction* OutEvent = FindFunctionForTest(ScriptClass, TEXT("OutEvent"));
		UFunction* DispatchEventCombinationMatrix = FindFunctionForTest(ScriptClass, TEXT("DispatchEventCombinationMatrix"));
		ASSERT_THAT(IsNotNull(PlainEvent, TEXT("plain BlueprintEvent should be generated")));
		ASSERT_THAT(IsNotNull(CallableEvent, TEXT("callable BlueprintEvent should be generated")));
		ASSERT_THAT(IsNotNull(PureConstEvent, TEXT("pure const BlueprintEvent should be generated")));
		ASSERT_THAT(IsNotNull(OutEvent, TEXT("out-param BlueprintEvent should be generated")));
		ASSERT_THAT(IsNotNull(DispatchEventCombinationMatrix, TEXT("event combination dispatcher should be generated")));
		if (PlainEvent == nullptr || CallableEvent == nullptr || PureConstEvent == nullptr
			|| OutEvent == nullptr || DispatchEventCombinationMatrix == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(PlainEvent->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("plain BlueprintEvent should carry FUNC_BlueprintEvent")));
		ASSERT_THAT(IsFalse(PlainEvent->HasAnyFunctionFlags(FUNC_BlueprintCallable | FUNC_BlueprintPure),
			TEXT("plain BlueprintEvent should not imply callable or pure flags")));

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(CallableEvent, FUNC_BlueprintEvent | FUNC_BlueprintCallable),
			TEXT("BlueprintEvent plus BlueprintCallable should carry both flags")));
		ASSERT_THAT(IsFalse(CallableEvent->HasAnyFunctionFlags(FUNC_BlueprintPure | FUNC_Const),
			TEXT("callable event should not accidentally become pure or const")));
		ASSERT_THAT(AreEqual(FString(TEXT("Callable Event")), CallableEvent->GetMetaData(TEXT("DisplayName")),
			TEXT("callable event DisplayName metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("event callable")), CallableEvent->GetMetaData(TEXT("Keywords")),
			TEXT("callable event Keywords metadata should round-trip")));

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(PureConstEvent, FUNC_BlueprintEvent | FUNC_BlueprintCallable | FUNC_BlueprintPure | FUNC_Const),
			TEXT("BlueprintPure BlueprintEvent const method should carry event/callable/pure/const flags")));
		ASSERT_THAT(AreEqual(FString(TEXT("PEV")), PureConstEvent->GetMetaData(TEXT("CompactNodeTitle")),
			TEXT("pure event CompactNodeTitle metadata should round-trip")));

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(OutEvent, FUNC_BlueprintEvent | FUNC_BlueprintCallable | FUNC_HasOutParms),
			TEXT("BlueprintEvent with &out should carry event/callable/out flags")));
		ASSERT_THAT(AreEqual(FString(TEXT("Label")), OutEvent->GetMetaData(TEXT("AdvancedDisplay")),
			TEXT("out-param event AdvancedDisplay metadata should round-trip")));

		FIntProperty* CallableValue = CastField<FIntProperty>(FindParameterForTest(CallableEvent, TEXT("Value")));
		FIntProperty* CallableReturn = CastField<FIntProperty>(CallableEvent->GetReturnProperty());
		FIntProperty* PureValue = CastField<FIntProperty>(FindParameterForTest(PureConstEvent, TEXT("Value")));
		FIntProperty* PureReturn = CastField<FIntProperty>(PureConstEvent->GetReturnProperty());
		FIntProperty* OutValue = CastField<FIntProperty>(FindParameterForTest(OutEvent, TEXT("Value")));
		FStrProperty* OutLabel = CastField<FStrProperty>(FindParameterForTest(OutEvent, TEXT("Label")));
		FIntProperty* OutParam = CastField<FIntProperty>(FindParameterForTest(OutEvent, TEXT("OutValue")));
		FIntProperty* OutReturn = CastField<FIntProperty>(OutEvent->GetReturnProperty());
		ASSERT_THAT(IsNotNull(CallableValue, TEXT("callable event int parameter should reflect")));
		ASSERT_THAT(IsNotNull(CallableReturn, TEXT("callable event int return should reflect")));
		ASSERT_THAT(IsNotNull(PureValue, TEXT("pure event int parameter should reflect")));
		ASSERT_THAT(IsNotNull(PureReturn, TEXT("pure event int return should reflect")));
		ASSERT_THAT(IsNotNull(OutValue, TEXT("out-param event input should reflect")));
		ASSERT_THAT(IsNotNull(OutLabel, TEXT("out-param event label should reflect")));
		ASSERT_THAT(IsNotNull(OutParam, TEXT("out-param event output should reflect")));
		ASSERT_THAT(IsNotNull(OutReturn, TEXT("out-param event return should reflect")));
		if (CallableValue == nullptr || CallableReturn == nullptr || PureValue == nullptr || PureReturn == nullptr
			|| OutValue == nullptr || OutLabel == nullptr || OutParam == nullptr || OutReturn == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(CallableReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("callable event return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(PureReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("pure event return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(OutParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("event &out parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(OutParam->HasAnyPropertyFlags(CPF_ReferenceParm),
			TEXT("event &out parameter should remain out-only")));
		ASSERT_THAT(IsTrue(OutReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("out-param event return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsFalse(OutValue->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("AdvancedDisplay should not mark the first input parameter")));
		ASSERT_THAT(IsTrue(OutLabel->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("AdvancedDisplay should mark the Label parameter")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("BlueprintEvent combination actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedBlueprintEventCall DirectOutInvoker(*TestRunner, Actor, TEXT("OutEvent"));
		ASSERT_THAT(IsTrue(DirectOutInvoker.IsValid(), TEXT("OutEvent should be directly invokable")));
		if (!DirectOutInvoker.IsValid())
		{
			return;
		}
		DirectOutInvoker.AddParam<int32>(25);
		DirectOutInvoker.AddParam<FString>(FString(TEXT("Direct")));
		FProperty* OutSlotProperty = nullptr;
		void* OutSlot = nullptr;
		ASSERT_THAT(IsTrue(DirectOutInvoker.AddParamSlot(OutSlotProperty, OutSlot),
			TEXT("OutEvent should expose reflected out slot")));
		FIntProperty* RuntimeOutParam = CastField<FIntProperty>(OutSlotProperty);
		ASSERT_THAT(IsNotNull(RuntimeOutParam, TEXT("OutEvent runtime out slot should be FIntProperty")));
		if (OutSlot == nullptr || RuntimeOutParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(36, DirectOutInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("direct OutEvent invocation should return script result")));
		ASSERT_THAT(AreEqual(31, RuntimeOutParam->GetPropertyValue(OutSlot),
			TEXT("direct OutEvent invocation should write out parameter")));

		FReflectedBlueprintEventCall DispatchInvoker(*TestRunner, Actor, TEXT("DispatchEventCombinationMatrix"));
		ASSERT_THAT(IsTrue(DispatchInvoker.IsValid(), TEXT("DispatchEventCombinationMatrix should be invokable")));
		if (!DispatchInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(131, DispatchInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("event combination dispatch should execute plain, callable, pure, and out-param events")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("PlainEventCalls"), 1,
			TEXT("plain event should execute once through dispatcher"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("CallableEventCalls"), 1,
			TEXT("callable event should execute once through dispatcher"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("OutEventCalls"), 2,
			TEXT("out-param event should count direct and dispatcher calls"))));
	}
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::BlueprintEventDefaultArgumentsAndRefParameterMatrix.
    TEST_METHOD(BlueprintEventDefaultArgumentsAndRefParameterMatrix)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionEventDefaultRefActor : AActor
			{
				UPROPERTY()
				int LastMutable = 0;

				UPROPERTY()
				FString LastLabel;

				UPROPERTY()
				int EventCallCount = 0;

				UFUNCTION(BlueprintEvent, BlueprintCallable, Category="Coverage|EventDefaults", meta=(AutoCreateRefTerm="Label"))
				int EventWithDefaults(int Value = 11, const FString&in Label = "DefaultLabel")
				{
					EventCallCount += 1;
					LastLabel = Label;
					return Value + Label.Len();
				}

				UFUNCTION(BlueprintEvent, BlueprintCallable, Category="Coverage|EventDefaults", meta=(DisplayName="Mutable Ref Event"))
				int EventWithMutableRef(int&inout MutableValue, int Bonus = 5)
				{
					EventCallCount += 1;
					MutableValue += Bonus;
					LastMutable = MutableValue;
					return MutableValue + 1;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|EventDefaults")
				int DispatchDefaultEvents()
				{
					int Score = EventWithDefaults();
					int Mutable = 20;
					Score += EventWithMutableRef(Mutable);
					return Score + Mutable;
				}
			}
			)AS");
        FUFunctionBlueprintEventFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionBlueprintEventDefaultRefMatrix.as"),TEXT("ACoverageUFunctionEventDefaultRefActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Actor->GetClass():nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("BlueprintEvent default/ref actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* EventWithDefaults = FindFunctionForTest(ScriptClass, TEXT("EventWithDefaults"));
		UFunction* EventWithMutableRef = FindFunctionForTest(ScriptClass, TEXT("EventWithMutableRef"));
		UFunction* DispatchDefaultEvents = FindFunctionForTest(ScriptClass, TEXT("DispatchDefaultEvents"));
		ASSERT_THAT(IsNotNull(EventWithDefaults, TEXT("EventWithDefaults should be generated")));
		ASSERT_THAT(IsNotNull(EventWithMutableRef, TEXT("EventWithMutableRef should be generated")));
		ASSERT_THAT(IsNotNull(DispatchDefaultEvents, TEXT("DispatchDefaultEvents should be generated")));
		if (EventWithDefaults == nullptr || EventWithMutableRef == nullptr || DispatchDefaultEvents == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(EventWithDefaults, FUNC_BlueprintEvent | FUNC_BlueprintCallable),
			TEXT("default BlueprintEvent should carry event and callable flags")));
		ASSERT_THAT(IsTrue(HasAllFunctionFlags(EventWithMutableRef, FUNC_BlueprintEvent | FUNC_BlueprintCallable | FUNC_HasOutParms),
			TEXT("mutable-ref BlueprintEvent should carry event/callable/out flags")));
		ASSERT_THAT(AreEqual(FString(TEXT("Label")), EventWithDefaults->GetMetaData(TEXT("AutoCreateRefTerm")),
			TEXT("event AutoCreateRefTerm metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("Mutable Ref Event")), EventWithMutableRef->GetMetaData(TEXT("DisplayName")),
			TEXT("event DisplayName metadata should round-trip")));
		ASSERT_THAT(AreEqual(FString(TEXT("11")), EventWithDefaults->GetMetaData(TEXT("CPP_Default_Value")),
			TEXT("BlueprintEvent int default argument should emit CPP_Default metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("DefaultLabel")), EventWithDefaults->GetMetaData(TEXT("CPP_Default_Label")),
			TEXT("BlueprintEvent FString default argument should emit CPP_Default metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("5")), EventWithMutableRef->GetMetaData(TEXT("CPP_Default_Bonus")),
			TEXT("BlueprintEvent ref function default bonus should emit CPP_Default metadata")));

		FIntProperty* DefaultValue = CastField<FIntProperty>(FindParameterForTest(EventWithDefaults, TEXT("Value")));
		FStrProperty* DefaultLabel = CastField<FStrProperty>(FindParameterForTest(EventWithDefaults, TEXT("Label")));
		FIntProperty* DefaultReturn = CastField<FIntProperty>(EventWithDefaults->GetReturnProperty());
		FIntProperty* MutableValue = CastField<FIntProperty>(FindParameterForTest(EventWithMutableRef, TEXT("MutableValue")));
		FIntProperty* Bonus = CastField<FIntProperty>(FindParameterForTest(EventWithMutableRef, TEXT("Bonus")));
		FIntProperty* MutableReturn = CastField<FIntProperty>(EventWithMutableRef->GetReturnProperty());
		ASSERT_THAT(IsNotNull(DefaultValue, TEXT("EventWithDefaults Value parameter should reflect")));
		ASSERT_THAT(IsNotNull(DefaultLabel, TEXT("EventWithDefaults Label parameter should reflect")));
		ASSERT_THAT(IsNotNull(DefaultReturn, TEXT("EventWithDefaults return should reflect")));
		ASSERT_THAT(IsNotNull(MutableValue, TEXT("EventWithMutableRef mutable value parameter should reflect")));
		ASSERT_THAT(IsNotNull(Bonus, TEXT("EventWithMutableRef bonus parameter should reflect")));
		ASSERT_THAT(IsNotNull(MutableReturn, TEXT("EventWithMutableRef return should reflect")));
		if (DefaultValue == nullptr || DefaultLabel == nullptr || DefaultReturn == nullptr
			|| MutableValue == nullptr || Bonus == nullptr || MutableReturn == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(DefaultLabel->HasAnyPropertyFlags(CPF_ConstParm | CPF_OutParm),
			TEXT("const FString&in event parameter should carry const/out reference flags")));
		ASSERT_THAT(IsTrue(MutableValue->HasAllPropertyFlags(CPF_OutParm | CPF_ReferenceParm),
			TEXT("int&inout event parameter should carry out/reference flags")));
		ASSERT_THAT(IsFalse(MutableValue->HasAnyPropertyFlags(CPF_ConstParm),
			TEXT("int&inout event parameter should not carry const flags")));
		ASSERT_THAT(IsTrue(DefaultReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("default event return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(MutableReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("mutable-ref event return should carry CPF_ReturnParm")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("BlueprintEvent default/ref actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedBlueprintEventCall DefaultsInvoker(*TestRunner, Actor, TEXT("EventWithDefaults"));
		ASSERT_THAT(IsTrue(DefaultsInvoker.IsValid(), TEXT("EventWithDefaults should be directly invokable")));
		if (!DefaultsInvoker.IsValid())
		{
			return;
		}
		DefaultsInvoker.AddParam<int32>(9);
		DefaultsInvoker.AddParam<FString>(FString(TEXT("Direct")));
		ASSERT_THAT(AreEqual(15, DefaultsInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("direct EventWithDefaults invocation should use explicit reflected parameters")));

		FReflectedBlueprintEventCall MutableInvoker(*TestRunner, Actor, TEXT("EventWithMutableRef"));
		ASSERT_THAT(IsTrue(MutableInvoker.IsValid(), TEXT("EventWithMutableRef should be directly invokable")));
		if (!MutableInvoker.IsValid())
		{
			return;
		}
		FProperty* MutableSlotProperty = nullptr;
		void* MutableSlot = nullptr;
		ASSERT_THAT(IsTrue(MutableInvoker.AddParamSlot(MutableSlotProperty, MutableSlot),
			TEXT("EventWithMutableRef should expose mutable inout slot")));
		FIntProperty* MutableSlotInt = CastField<FIntProperty>(MutableSlotProperty);
		ASSERT_THAT(IsNotNull(MutableSlotInt, TEXT("EventWithMutableRef mutable slot should be FIntProperty")));
		if (MutableSlot == nullptr || MutableSlotInt == nullptr)
		{
			return;
		}
		MutableSlotInt->SetPropertyValue(MutableSlot, 7);
		MutableInvoker.AddParam<int32>(3);
		ASSERT_THAT(AreEqual(11, MutableInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("direct EventWithMutableRef invocation should return updated mutable value plus one")));
		ASSERT_THAT(AreEqual(10, MutableSlotInt->GetPropertyValue(MutableSlot),
			TEXT("direct EventWithMutableRef invocation should mutate caller slot")));

		FReflectedBlueprintEventCall DispatchInvoker(*TestRunner, Actor, TEXT("DispatchDefaultEvents"));
		ASSERT_THAT(IsTrue(DispatchInvoker.IsValid(), TEXT("DispatchDefaultEvents should be invokable")));
		if (!DispatchInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(74, DispatchInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("dispatch should execute default-argument event and mutable-ref event")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("EventCallCount"), 4,
			TEXT("event call count should include direct and dispatch invocations"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastMutable"), 25,
			TEXT("dispatch mutable-ref event should store the updated local mutable value"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastLabel"), FString(TEXT("DefaultLabel")),
			TEXT("dispatch default event should use FString default argument"))));
	}
};
}
#endif
