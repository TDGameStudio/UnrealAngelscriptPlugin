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
#include "UObject/NoExportTypes.h"
#include "Templates/SubclassOf.h"
#include <type_traits>

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptUFunctionParameterLayoutTests
{
    struct FUFunctionParameterLayoutFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-parameter-layout")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction parameter-layout script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionParameterLayout_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction parameter-layout Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASUFunctionParameterLayout_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction parameter-layout World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction parameter-layout GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionParameterLayoutFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    // Own initialized UE parameter storage for both value inputs and output slots.
    struct FReflectedParameterLayoutCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedParameterLayoutCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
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
            else if constexpr(std::is_same_v<ValueType,uint8>)
            {
                const auto* Typed=CastField<FByteProperty>(Property);
                if(!Test.TestNotNull(TEXT("uint8 input requires FByteProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else if constexpr(std::is_same_v<ValueType,int32>)
            {
                const auto* Typed=CastField<FIntProperty>(Property);
                if(!Test.TestNotNull(TEXT("int32 input requires FIntProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else if constexpr(std::is_same_v<ValueType,double>)
            {
                const auto* Typed=CastField<FDoubleProperty>(Property);
                if(!Test.TestNotNull(TEXT("double input requires FDoubleProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else if constexpr(std::is_same_v<ValueType,FName>)
            {
                const auto* Typed=CastField<FNameProperty>(Property);
                if(!Test.TestNotNull(TEXT("FName input requires FNameProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else if constexpr(std::is_same_v<ValueType,FString>)
            {
                const auto* Typed=CastField<FStrProperty>(Property);
                if(!Test.TestNotNull(TEXT("FString input requires FStrProperty"),Typed)){Valid=false;return;}
                Typed->SetPropertyValue(Slot,Value);
            }
            else if constexpr(std::is_same_v<ValueType,FVector>||std::is_same_v<ValueType,FLinearColor>)
            {
                const auto* Typed=CastField<FStructProperty>(Property);
                if(!Test.TestNotNull(TEXT("Native struct input requires FStructProperty"),Typed)
                    ||!Test.TestEqual(TEXT("Native input must retain its exact struct type"),Typed->Struct.Get(),TBaseStructure<ValueType>::Get())){Valid=false;return;}
                Typed->CopyCompleteValue(Slot,&Value);
            }
            else if constexpr(std::is_pointer_v<ValueType>)
            {
                static_assert(std::is_base_of_v<UObject,std::remove_pointer_t<ValueType>>,"Only UObject pointers are supported");
                const auto* Typed=CastField<FObjectPropertyBase>(Property);
                if(!Test.TestNotNull(TEXT("Object input requires FObjectPropertyBase"),Typed)){Valid=false;return;}
                Typed->SetObjectPropertyValue(Slot,Value);
            }
            else
            {
                static_assert(std::is_same_v<ValueType,TSubclassOf<AActor>>,"This fixture accepts TSubclassOf<AActor>");
                const auto* Typed=CastField<FClassProperty>(Property);
                if(!Test.TestNotNull(TEXT("Subclass input requires FClassProperty"),Typed)){Valid=false;return;}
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
    template<typename ValueType>
    bool GetStructByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,ValueType& Out)
    {
        const auto* Property=Object?FindFProperty<FStructProperty>(Object->GetClass(),Name):nullptr;
        if(!Test.TestNotNull(Name,Property)||!Test.TestEqual(TEXT("Reflected field must retain native struct type"),Property->Struct.Get(),TBaseStructure<ValueType>::Get()))return false;
        Out=*Property->ContainerPtrToValuePtr<ValueType>(Object);return true;
    }
TEST_CLASS_WITH_FLAGS(UFunctionParameterLayout,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::PrimitiveParameterOrderAndOutLayoutMatrix.
	TEST_METHOD(PrimitiveParameterOrderAndOutLayoutMatrix)
	{

		const FString ScriptSource=TEXT(R"AS(
			UENUM(BlueprintType)
			enum ECoverageUFunctionOrderState
			{
				OrderStateIdle = 0,
				OrderStateActive = 2
			}

			UCLASS()
			class ACoverageUFunctionPrimitiveOrderActor : AActor
			{
				UPROPERTY()
				int LastOutScore = 0;

				UFUNCTION(BlueprintCallable, Category="Coverage|Layout", meta=(DisplayName="Ordered Parameter Matrix", AdvancedDisplay="Ratio,ObjectValue"))
				int ConsumeOrdered(bool bEnabled, uint8 ByteValue, ECoverageUFunctionOrderState State, double Ratio, UObject ObjectValue, int&out OutScore)
				{
					OutScore = (bEnabled ? 1 : 0) + int(ByteValue) + int(State) + int(Ratio) + (ObjectValue != nullptr ? 10 : 0);
					LastOutScore = OutScore;
					return OutScore;
				}
			}
			)AS");
		FUFunctionParameterLayoutFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionPrimitiveOrderLayout.as"),TEXT("ACoverageUFunctionPrimitiveOrderActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionPrimitiveOrderActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("primitive order UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* ConsumeOrdered = FindFunctionForTest(ScriptClass, TEXT("ConsumeOrdered"));
		ASSERT_THAT(IsNotNull(ConsumeOrdered, TEXT("ordered primitive UFUNCTION should be generated")));
		if (ConsumeOrdered == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("Ordered Parameter Matrix")), ConsumeOrdered->GetMetaData(TEXT("DisplayName")),
			TEXT("ordered UFUNCTION DisplayName metadata should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("Ratio,ObjectValue")), ConsumeOrdered->GetMetaData(TEXT("AdvancedDisplay")),
			TEXT("ordered UFUNCTION AdvancedDisplay metadata should be preserved")));

		const FName ExpectedInputOrder[] = {
			TEXT("bEnabled"),
			TEXT("ByteValue"),
			TEXT("State"),
			TEXT("Ratio"),
			TEXT("ObjectValue"),
			TEXT("OutScore"),
		};
		const int32 ExpectedInputCount = static_cast<int32>(UE_ARRAY_COUNT(ExpectedInputOrder));
		int32 InputIndex = 0;
		for (TFieldIterator<FProperty> It(ConsumeOrdered); It && It->HasAnyPropertyFlags(CPF_Parm); ++It)
		{
			if (It->HasAnyPropertyFlags(CPF_ReturnParm))
			{
				continue;
			}

			ASSERT_THAT(IsTrue(InputIndex < ExpectedInputCount,
				TEXT("ordered UFUNCTION should not expose extra input parameters")));
			if (InputIndex >= ExpectedInputCount)
			{
				return;
			}
			ASSERT_THAT(AreEqual(ExpectedInputOrder[InputIndex], It->GetFName(),
				TEXT("ordered UFUNCTION input parameter order should match declaration order")));
			++InputIndex;
		}
		ASSERT_THAT(AreEqual(ExpectedInputCount, InputIndex,
			TEXT("ordered UFUNCTION should expose every declared input parameter")));

		FBoolProperty* EnabledParam = CastField<FBoolProperty>(FindParameterForTest(ConsumeOrdered, TEXT("bEnabled")));
		FByteProperty* ByteParam = CastField<FByteProperty>(FindParameterForTest(ConsumeOrdered, TEXT("ByteValue")));
		FEnumProperty* StateParam = CastField<FEnumProperty>(FindParameterForTest(ConsumeOrdered, TEXT("State")));
		FDoubleProperty* RatioParam = CastField<FDoubleProperty>(FindParameterForTest(ConsumeOrdered, TEXT("Ratio")));
		FObjectProperty* ObjectParam = CastField<FObjectProperty>(FindParameterForTest(ConsumeOrdered, TEXT("ObjectValue")));
		FIntProperty* OutScoreParam = CastField<FIntProperty>(FindParameterForTest(ConsumeOrdered, TEXT("OutScore")));
		FIntProperty* ReturnValue = CastField<FIntProperty>(FindParameterForTest(ConsumeOrdered, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(EnabledParam, TEXT("bool parameter should reflect as FBoolProperty")));
		ASSERT_THAT(IsNotNull(ByteParam, TEXT("uint8 parameter should reflect as FByteProperty")));
		ASSERT_THAT(IsNotNull(StateParam, TEXT("UENUM parameter should reflect as FEnumProperty")));
		ASSERT_THAT(IsNotNull(RatioParam, TEXT("double parameter should reflect as FDoubleProperty")));
		ASSERT_THAT(IsNotNull(ObjectParam, TEXT("UObject parameter should reflect as FObjectProperty")));
		ASSERT_THAT(IsNotNull(OutScoreParam, TEXT("int &out parameter should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(ReturnValue, TEXT("ordered UFUNCTION return should reflect as FIntProperty")));
		if (EnabledParam == nullptr || ByteParam == nullptr || StateParam == nullptr || RatioParam == nullptr
			|| ObjectParam == nullptr || OutScoreParam == nullptr || ReturnValue == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(UObject::StaticClass(), ObjectParam->PropertyClass.Get(),
			TEXT("UObject parameter should preserve UObject class")));
		ASSERT_THAT(IsTrue(OutScoreParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("ordered int &out parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(OutScoreParam->HasAnyPropertyFlags(CPF_ConstParm | CPF_ReturnParm),
			TEXT("ordered int &out parameter should not carry const or return flags")));
		ASSERT_THAT(IsTrue(ReturnValue->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("ordered UFUNCTION return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(ConsumeOrdered->HasAnyFunctionFlags(FUNC_HasOutParms),
			TEXT("ordered UFUNCTION with out parameter and return should set FUNC_HasOutParms")));

		AActor* Actor=Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("primitive order UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedParameterLayoutCall Invoker(*TestRunner, Actor, TEXT("ConsumeOrdered"));
		ASSERT_THAT(IsTrue(Invoker.IsValid(), TEXT("ConsumeOrdered should be invokable")));
		if (!Invoker.IsValid())
		{
			return;
		}
		Invoker.AddParam<bool>(true);
		Invoker.AddParam<uint8>(4);
		FProperty* ParamProperty = nullptr;
		void* ParamSlot = nullptr;
		ASSERT_THAT(IsTrue(Invoker.AddParamSlot(ParamProperty, ParamSlot),
			TEXT("ConsumeOrdered should expose enum parameter slot")));
		FEnumProperty* RuntimeStateParam = CastField<FEnumProperty>(ParamProperty);
		ASSERT_THAT(IsNotNull(RuntimeStateParam, TEXT("runtime enum slot should be FEnumProperty")));
		if (ParamSlot == nullptr || RuntimeStateParam == nullptr)
		{
			return;
		}
		RuntimeStateParam->GetUnderlyingProperty()->SetIntPropertyValue(ParamSlot, static_cast<int64>(2));
		Invoker.AddParam<double>(25.0);
		Invoker.AddParam<UObject*>(Actor);
		FProperty* OutProperty = nullptr;
		void* OutSlot = nullptr;
		ASSERT_THAT(IsTrue(Invoker.AddParamSlot(OutProperty, OutSlot),
			TEXT("ConsumeOrdered should expose out parameter slot")));
		FIntProperty* RuntimeOutParam = CastField<FIntProperty>(OutProperty);
		ASSERT_THAT(IsNotNull(RuntimeOutParam, TEXT("runtime out slot should be FIntProperty")));
		if (OutSlot == nullptr || RuntimeOutParam == nullptr)
		{
			return;
		}
		RuntimeOutParam->SetPropertyValue(OutSlot, 0);
		ASSERT_THAT(AreEqual(42, Invoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("ordered primitive UFUNCTION should execute through reflection")));
		ASSERT_THAT(AreEqual(42, RuntimeOutParam->GetPropertyValue(OutSlot),
			TEXT("ordered int &out parameter should write caller buffer")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastOutScore"), 42,
			TEXT("ordered UFUNCTION should update script state"))));
	}

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::DefaultArgumentsAndOutFlagLayout.
	TEST_METHOD(DefaultArgumentsAndOutFlagLayout)
	{

		const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionDefaultOutActor : AActor
			{
				UPROPERTY()
				int LastInput = 0;

				UPROPERTY()
				int LastOutput = 0;

				UFUNCTION(BlueprintCallable, Category="Coverage|Defaults")
				int AddDefaults(int Base, int Delta = 7, int Extra = 3)
				{
					LastInput = Base + Delta + Extra;
					return LastInput;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Out")
				void WriteOutput(int Input, int&out Output)
				{
					Output = Input + 5;
					LastOutput = Output;
				}
			}
			)AS");
		FUFunctionParameterLayoutFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionDefaultOutLayout.as"),TEXT("ACoverageUFunctionDefaultOutActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionDefaultOutActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("default/out UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* AddDefaults = FindFunctionForTest(ScriptClass, TEXT("AddDefaults"));
		UFunction* WriteOutput = FindFunctionForTest(ScriptClass, TEXT("WriteOutput"));
		ASSERT_THAT(IsNotNull(AddDefaults, TEXT("default argument UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(WriteOutput, TEXT("out parameter UFUNCTION should be generated")));
		if (AddDefaults == nullptr || WriteOutput == nullptr)
		{
			return;
		}

		FIntProperty* BaseParam = CastField<FIntProperty>(FindParameterForTest(AddDefaults, TEXT("Base")));
		FIntProperty* DeltaParam = CastField<FIntProperty>(FindParameterForTest(AddDefaults, TEXT("Delta")));
		FIntProperty* ExtraParam = CastField<FIntProperty>(FindParameterForTest(AddDefaults, TEXT("Extra")));
		FIntProperty* AddReturnValue = CastField<FIntProperty>(FindParameterForTest(AddDefaults, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(BaseParam, TEXT("Base default-matrix parameter should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(DeltaParam, TEXT("Delta default-matrix parameter should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(ExtraParam, TEXT("Extra default-matrix parameter should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(AddReturnValue, TEXT("AddDefaults return value should reflect as FIntProperty")));
		if (BaseParam == nullptr || DeltaParam == nullptr || ExtraParam == nullptr || AddReturnValue == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsFalse(BaseParam->HasAnyPropertyFlags(CPF_OutParm | CPF_ReturnParm),
			TEXT("non-default input parameter should be a plain input parameter")));
		ASSERT_THAT(AreEqual(FString(TEXT("7")), AddDefaults->GetMetaData(TEXT("CPP_Default_Delta")),
			TEXT("Delta default argument should round-trip through CPP_Default metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("3")), AddDefaults->GetMetaData(TEXT("CPP_Default_Extra")),
			TEXT("Extra default argument should round-trip through CPP_Default metadata")));
		ASSERT_THAT(IsTrue(AddReturnValue->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("default argument UFUNCTION return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(AddDefaults->HasAnyFunctionFlags(FUNC_HasOutParms),
			TEXT("returning UFUNCTION should set FUNC_HasOutParms for the return slot")));

		FIntProperty* InputParam = CastField<FIntProperty>(FindParameterForTest(WriteOutput, TEXT("Input")));
		FIntProperty* OutputParam = CastField<FIntProperty>(FindParameterForTest(WriteOutput, TEXT("Output")));
		ASSERT_THAT(IsNotNull(InputParam, TEXT("WriteOutput input should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(OutputParam, TEXT("WriteOutput output should reflect as FIntProperty")));
		if (InputParam == nullptr || OutputParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsFalse(InputParam->HasAnyPropertyFlags(CPF_OutParm | CPF_ReturnParm),
			TEXT("WriteOutput input should remain a plain input parameter")));
		ASSERT_THAT(IsTrue(OutputParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("int &out parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(OutputParam->HasAnyPropertyFlags(CPF_ConstParm | CPF_ReturnParm),
			TEXT("int &out parameter should not carry const or return flags")));
		ASSERT_THAT(IsTrue(WriteOutput->HasAnyFunctionFlags(FUNC_HasOutParms),
			TEXT("out parameter UFUNCTION should set FUNC_HasOutParms")));

		AActor* Actor=Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("default/out UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedParameterLayoutCall AddInvoker(*TestRunner, Actor, TEXT("AddDefaults"));
		ASSERT_THAT(IsTrue(AddInvoker.IsValid(), TEXT("AddDefaults should be invokable through reflection")));
		if (!AddInvoker.IsValid())
		{
			return;
		}
		AddInvoker.AddParam<int32>(20);
		AddInvoker.AddParam<int32>(11);
		AddInvoker.AddParam<int32>(11);
		ASSERT_THAT(AreEqual(42, AddInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("default argument UFUNCTION should execute with reflected explicit parameters")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastInput"), 42,
			TEXT("default argument UFUNCTION should update reflected state"))));

		FReflectedParameterLayoutCall OutInvoker(*TestRunner, Actor, TEXT("WriteOutput"));
		ASSERT_THAT(IsTrue(OutInvoker.IsValid(), TEXT("WriteOutput should be invokable through reflection")));
		if (!OutInvoker.IsValid())
		{
			return;
		}
		OutInvoker.AddParam<int32>(37);
		FProperty* OutputSlotProperty = nullptr;
		void* OutputSlot = nullptr;
		ASSERT_THAT(IsTrue(OutInvoker.AddParamSlot(OutputSlotProperty, OutputSlot),
			TEXT("WriteOutput should expose the int &out parameter slot")));
		FIntProperty* OutputSlotIntProperty = CastField<FIntProperty>(OutputSlotProperty);
		ASSERT_THAT(IsNotNull(OutputSlotIntProperty, TEXT("WriteOutput out slot should be an FIntProperty")));
		if (OutputSlot == nullptr || OutputSlotIntProperty == nullptr)
		{
			return;
		}
		OutputSlotIntProperty->SetPropertyValue(OutputSlot, 0);
		ASSERT_THAT(IsTrue(OutInvoker.Call(), TEXT("WriteOutput should write the reflected out parameter")));
		ASSERT_THAT(AreEqual(42, OutputSlotIntProperty->GetPropertyValue(OutputSlot),
			TEXT("int &out value should be written into caller buffer")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastOutput"), 42,
			TEXT("out parameter UFUNCTION should update reflected state"))));
	}

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::DefaultArgumentTypeConversionMatrix.
	TEST_METHOD(DefaultArgumentTypeConversionMatrix)
	{

		const FString ScriptSource=TEXT(R"AS(
			UENUM(BlueprintType)
			enum EUFunctionDefaultChoice
			{
				First = 1,
				Second = 2,
				Third = 3,
			}

			UCLASS()
			class ACoverageUFunctionDefaultTypeActor : AActor
			{
				UPROPERTY()
				FString LastSummary;

				UPROPERTY()
				int LastScore = 0;

				UFUNCTION(BlueprintCallable, Category="Coverage|Defaults")
				int ApplyDefaultTypeMatrix(bool bEnabled = true, FName NameValue = n"DefaultName", FString Label = "DefaultLabel", EUFunctionDefaultChoice Choice = EUFunctionDefaultChoice::Second, UObject ObjectValue = nullptr, TSubclassOf<AActor> ActorClass = nullptr)
				{
					LastScore = (bEnabled ? 1 : 0)
						+ NameValue.ToString().Len()
						+ Label.Len()
						+ int(Choice)
						+ (ObjectValue != nullptr ? 10 : 0)
						+ (ActorClass != nullptr ? 20 : 0);
					LastSummary = NameValue.ToString() + ":" + Label;
					return LastScore;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Defaults")
				int ApplyStructDefaultMatrix(FVector Location = FVector(1.0, 2.0, 3.0), FLinearColor Color = FLinearColor::Red)
				{
					LastScore = int(Location.X + Location.Y + Location.Z + Color.R + Color.G + Color.B + Color.A);
					return LastScore;
				}
			}
			)AS");
		FUFunctionParameterLayoutFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionDefaultTypeConversion.as"),TEXT("ACoverageUFunctionDefaultTypeActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionDefaultTypeActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("default type conversion UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* ApplyDefaultTypeMatrix = FindFunctionForTest(ScriptClass, TEXT("ApplyDefaultTypeMatrix"));
		UFunction* ApplyStructDefaultMatrix = FindFunctionForTest(ScriptClass, TEXT("ApplyStructDefaultMatrix"));
		ASSERT_THAT(IsNotNull(ApplyDefaultTypeMatrix, TEXT("default type conversion UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ApplyStructDefaultMatrix, TEXT("struct default conversion UFUNCTION should be generated")));
		if (ApplyDefaultTypeMatrix == nullptr || ApplyStructDefaultMatrix == nullptr)
		{
			return;
		}

		FBoolProperty* EnabledParam = CastField<FBoolProperty>(FindParameterForTest(ApplyDefaultTypeMatrix, TEXT("bEnabled")));
		FNameProperty* NameParam = CastField<FNameProperty>(FindParameterForTest(ApplyDefaultTypeMatrix, TEXT("NameValue")));
		FStrProperty* LabelParam = CastField<FStrProperty>(FindParameterForTest(ApplyDefaultTypeMatrix, TEXT("Label")));
		FEnumProperty* ChoiceParam = CastField<FEnumProperty>(FindParameterForTest(ApplyDefaultTypeMatrix, TEXT("Choice")));
		FObjectProperty* ObjectParam = CastField<FObjectProperty>(FindParameterForTest(ApplyDefaultTypeMatrix, TEXT("ObjectValue")));
		FClassProperty* ActorClassParam = CastField<FClassProperty>(FindParameterForTest(ApplyDefaultTypeMatrix, TEXT("ActorClass")));
		FIntProperty* DefaultReturnParam = CastField<FIntProperty>(FindParameterForTest(ApplyDefaultTypeMatrix, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(EnabledParam, TEXT("bool default parameter should reflect as FBoolProperty")));
		ASSERT_THAT(IsNotNull(NameParam, TEXT("FName default parameter should reflect as FNameProperty")));
		ASSERT_THAT(IsNotNull(LabelParam, TEXT("FString default parameter should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(ChoiceParam, TEXT("UENUM default parameter should reflect as FEnumProperty")));
		ASSERT_THAT(IsNotNull(ObjectParam, TEXT("UObject default parameter should reflect as FObjectProperty")));
		ASSERT_THAT(IsNotNull(ActorClassParam, TEXT("TSubclassOf default parameter should reflect as FClassProperty")));
		ASSERT_THAT(IsNotNull(DefaultReturnParam, TEXT("default type matrix return should reflect as FIntProperty")));
		if (EnabledParam == nullptr || NameParam == nullptr || LabelParam == nullptr || ChoiceParam == nullptr
			|| ObjectParam == nullptr || ActorClassParam == nullptr || DefaultReturnParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("true")), ApplyDefaultTypeMatrix->GetMetaData(TEXT("CPP_Default_bEnabled")),
			TEXT("bool default should round-trip through CPP_Default metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("DefaultName")), ApplyDefaultTypeMatrix->GetMetaData(TEXT("CPP_Default_NameValue")),
			TEXT("FName literal default should convert to Unreal metadata form")));
		ASSERT_THAT(AreEqual(FString(TEXT("DefaultLabel")), ApplyDefaultTypeMatrix->GetMetaData(TEXT("CPP_Default_Label")),
			TEXT("FString default should trim quotes in CPP_Default metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Second")), ApplyDefaultTypeMatrix->GetMetaData(TEXT("CPP_Default_Choice")),
			TEXT("enum default should strip enum scope in CPP_Default metadata")));
		ASSERT_THAT(AreEqual(FString(), ApplyDefaultTypeMatrix->GetMetaData(TEXT("CPP_Default_ObjectValue")),
			TEXT("nullptr UObject default should convert to an empty Unreal object default")));
		ASSERT_THAT(AreEqual(FString(), ApplyDefaultTypeMatrix->GetMetaData(TEXT("CPP_Default_ActorClass")),
			TEXT("nullptr TSubclassOf default should convert to an empty Unreal class default")));
		ASSERT_THAT(AreEqual(UObject::StaticClass(), ObjectParam->PropertyClass.Get(),
			TEXT("default UObject parameter should preserve UObject class")));
		ASSERT_THAT(AreEqual(AActor::StaticClass(), ActorClassParam->MetaClass.Get(),
			TEXT("default TSubclassOf parameter should preserve AActor metaclass")));
		ASSERT_THAT(IsTrue(DefaultReturnParam->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("default type matrix return should carry CPF_ReturnParm")));

		FStructProperty* LocationParam = CastField<FStructProperty>(FindParameterForTest(ApplyStructDefaultMatrix, TEXT("Location")));
		FStructProperty* ColorParam = CastField<FStructProperty>(FindParameterForTest(ApplyStructDefaultMatrix, TEXT("Color")));
		FIntProperty* StructDefaultReturnParam = CastField<FIntProperty>(FindParameterForTest(ApplyStructDefaultMatrix, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(LocationParam, TEXT("FVector default parameter should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(ColorParam, TEXT("FLinearColor default parameter should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(StructDefaultReturnParam, TEXT("struct default matrix return should reflect as FIntProperty")));
		if (LocationParam == nullptr || ColorParam == nullptr || StructDefaultReturnParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(TBaseStructure<FVector>::Get(), LocationParam->Struct.Get(),
			TEXT("FVector default parameter should preserve native struct type")));
		ASSERT_THAT(AreEqual(TBaseStructure<FLinearColor>::Get(), ColorParam->Struct.Get(),
			TEXT("FLinearColor default parameter should preserve native struct type")));
		ASSERT_THAT(AreEqual(FString(TEXT("1.000000,2.000000,3.000000")), ApplyStructDefaultMatrix->GetMetaData(TEXT("CPP_Default_Location")),
			TEXT("FVector constructor default should convert to Unreal vector metadata")));
		ASSERT_THAT(AreEqual(FLinearColor::Red.ToString(), ApplyStructDefaultMatrix->GetMetaData(TEXT("CPP_Default_Color")),
			TEXT("FLinearColor named constant default should convert to Unreal color metadata")));

		AActor* Actor=Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("default type conversion actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedParameterLayoutCall DefaultInvoker(*TestRunner, Actor, TEXT("ApplyDefaultTypeMatrix"));
		ASSERT_THAT(IsTrue(DefaultInvoker.IsValid(), TEXT("ApplyDefaultTypeMatrix should be invokable")));
		if (!DefaultInvoker.IsValid())
		{
			return;
		}
		DefaultInvoker.AddParam<bool>(false);
		DefaultInvoker.AddParam<FName>(FName(TEXT("RuntimeName")));
		DefaultInvoker.AddParam<FString>(FString(TEXT("RuntimeLabel")));
		FProperty* ChoiceSlotProperty = nullptr;
		void* ChoiceSlot = nullptr;
		ASSERT_THAT(IsTrue(DefaultInvoker.AddParamSlot(ChoiceSlotProperty, ChoiceSlot),
			TEXT("ApplyDefaultTypeMatrix should expose enum parameter slot")));
		FEnumProperty* RuntimeChoiceParam = CastField<FEnumProperty>(ChoiceSlotProperty);
		ASSERT_THAT(IsNotNull(RuntimeChoiceParam, TEXT("runtime enum default slot should be FEnumProperty")));
		if (ChoiceSlot == nullptr || RuntimeChoiceParam == nullptr)
		{
			return;
		}
		RuntimeChoiceParam->GetUnderlyingProperty()->SetIntPropertyValue(ChoiceSlot, static_cast<int64>(3));
		DefaultInvoker.AddParam<UObject*>(Actor);
		DefaultInvoker.AddParam<TSubclassOf<AActor>>(TSubclassOf<AActor>(ScriptClass));
		ASSERT_THAT(AreEqual(56, DefaultInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("default type matrix should execute with explicit runtime values")));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastSummary"), FString(TEXT("RuntimeName:RuntimeLabel")),
			TEXT("default type matrix should update string summary state"))));

		FReflectedParameterLayoutCall StructDefaultInvoker(*TestRunner, Actor, TEXT("ApplyStructDefaultMatrix"));
		ASSERT_THAT(IsTrue(StructDefaultInvoker.IsValid(), TEXT("ApplyStructDefaultMatrix should be invokable")));
		if (!StructDefaultInvoker.IsValid())
		{
			return;
		}
		StructDefaultInvoker.AddParam<FVector>(FVector(10.0, 20.0, 5.0));
		StructDefaultInvoker.AddParam<FLinearColor>(FLinearColor(1.0f, 2.0f, 3.0f, 1.0f));
		ASSERT_THAT(AreEqual(42, StructDefaultInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("struct default matrix should execute with explicit FVector and FLinearColor values")));
	}

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::ReferenceDirectionFlagAndRuntimeMatrix.
	TEST_METHOD(ReferenceDirectionFlagAndRuntimeMatrix)
	{

		const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionReferenceDirectionActor : AActor
			{
				UPROPERTY()
				int LastReadScore = 0;

				UPROPERTY()
				bool bInoutSawOriginal = false;

				UPROPERTY()
				FString LastLabel;

				UPROPERTY()
				FVector LastVector = FVector::ZeroVector;

				UFUNCTION(BlueprintCallable, Category="Coverage|References")
				int ReadConstRefs(const int&in Count, const FString&in Label, const FVector&in Location)
				{
					LastReadScore = Count + Label.Len() + int(Location.X);
					LastLabel = Label;
					LastVector = Location;
					return LastReadScore;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|References")
				void FillOutRefs(int&out Count, FString&out Label, FVector&out Location)
				{
					Count = 42;
					Label = "OutLabel";
					Location = FVector(4.0, 5.0, 6.0);
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|References")
				int MutateInoutRefs(int&inout Count, FString&inout Label, FVector&inout Location)
				{
					bInoutSawOriginal = Count == 10 && Label == "InLabel" && Location.X == 1.0;
					Count += 5;
					Label += "|Mutated";
					Location += FVector(2.0, 3.0, 4.0);
					return Count + Label.Len() + int(Location.Z);
				}
			}
			)AS");
		FUFunctionParameterLayoutFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionReferenceDirectionMatrix.as"),TEXT("ACoverageUFunctionReferenceDirectionActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionReferenceDirectionActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("reference-direction UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* ReadConstRefs = FindFunctionForTest(ScriptClass, TEXT("ReadConstRefs"));
		UFunction* FillOutRefs = FindFunctionForTest(ScriptClass, TEXT("FillOutRefs"));
		UFunction* MutateInoutRefs = FindFunctionForTest(ScriptClass, TEXT("MutateInoutRefs"));
		ASSERT_THAT(IsNotNull(ReadConstRefs, TEXT("ReadConstRefs should be generated")));
		ASSERT_THAT(IsNotNull(FillOutRefs, TEXT("FillOutRefs should be generated")));
		ASSERT_THAT(IsNotNull(MutateInoutRefs, TEXT("MutateInoutRefs should be generated")));
		if (ReadConstRefs == nullptr || FillOutRefs == nullptr || MutateInoutRefs == nullptr)
		{
			return;
		}

		FIntProperty* ConstCountParam = CastField<FIntProperty>(FindParameterForTest(ReadConstRefs, TEXT("Count")));
		FStrProperty* ConstLabelParam = CastField<FStrProperty>(FindParameterForTest(ReadConstRefs, TEXT("Label")));
		FStructProperty* ConstLocationParam = CastField<FStructProperty>(FindParameterForTest(ReadConstRefs, TEXT("Location")));
		FIntProperty* ConstReturnParam = CastField<FIntProperty>(FindParameterForTest(ReadConstRefs, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(ConstCountParam, TEXT("const int &in should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(ConstLabelParam, TEXT("const FString &in should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(ConstLocationParam, TEXT("const FVector &in should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(ConstReturnParam, TEXT("ReadConstRefs return should reflect as FIntProperty")));
		if (ConstCountParam == nullptr || ConstLabelParam == nullptr || ConstLocationParam == nullptr || ConstReturnParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ConstCountParam->HasAllPropertyFlags(CPF_ConstParm | CPF_OutParm | CPF_ReferenceParm),
			TEXT("const int &in should carry const/out/reference flags")));
		ASSERT_THAT(IsTrue(ConstLabelParam->HasAllPropertyFlags(CPF_ConstParm | CPF_OutParm | CPF_ReferenceParm),
			TEXT("const FString &in should carry const/out/reference flags")));
		ASSERT_THAT(IsTrue(ConstLocationParam->HasAllPropertyFlags(CPF_ConstParm | CPF_OutParm | CPF_ReferenceParm),
			TEXT("const FVector &in should carry const/out/reference flags")));
		ASSERT_THAT(AreEqual(TBaseStructure<FVector>::Get(), ConstLocationParam->Struct.Get(),
			TEXT("const FVector &in should preserve the FVector struct type")));
		ASSERT_THAT(IsTrue(ReadConstRefs->HasAnyFunctionFlags(FUNC_HasOutParms),
			TEXT("reference input plus return should set FUNC_HasOutParms")));

		FIntProperty* OutCountParam = CastField<FIntProperty>(FindParameterForTest(FillOutRefs, TEXT("Count")));
		FStrProperty* OutLabelParam = CastField<FStrProperty>(FindParameterForTest(FillOutRefs, TEXT("Label")));
		FStructProperty* OutLocationParam = CastField<FStructProperty>(FindParameterForTest(FillOutRefs, TEXT("Location")));
		ASSERT_THAT(IsNotNull(OutCountParam, TEXT("int &out should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(OutLabelParam, TEXT("FString &out should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(OutLocationParam, TEXT("FVector &out should reflect as FStructProperty")));
		if (OutCountParam == nullptr || OutLabelParam == nullptr || OutLocationParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(OutCountParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("int &out should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(OutCountParam->HasAnyPropertyFlags(CPF_ConstParm | CPF_ReturnParm),
			TEXT("int &out should not carry const or return flags")));
		ASSERT_THAT(IsTrue(OutLabelParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("FString &out should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(OutLabelParam->HasAnyPropertyFlags(CPF_ConstParm | CPF_ReturnParm),
			TEXT("FString &out should not carry const or return flags")));
		ASSERT_THAT(IsTrue(OutLocationParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("FVector &out should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(OutLocationParam->HasAnyPropertyFlags(CPF_ConstParm | CPF_ReturnParm),
			TEXT("FVector &out should not carry const or return flags")));
		ASSERT_THAT(IsTrue(FillOutRefs->HasAnyFunctionFlags(FUNC_HasOutParms),
			TEXT("out-parameter UFUNCTION should set FUNC_HasOutParms")));

		FIntProperty* InoutCountParam = CastField<FIntProperty>(FindParameterForTest(MutateInoutRefs, TEXT("Count")));
		FStrProperty* InoutLabelParam = CastField<FStrProperty>(FindParameterForTest(MutateInoutRefs, TEXT("Label")));
		FStructProperty* InoutLocationParam = CastField<FStructProperty>(FindParameterForTest(MutateInoutRefs, TEXT("Location")));
		FIntProperty* InoutReturnParam = CastField<FIntProperty>(FindParameterForTest(MutateInoutRefs, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(InoutCountParam, TEXT("int &inout should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(InoutLabelParam, TEXT("FString &inout should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(InoutLocationParam, TEXT("FVector &inout should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(InoutReturnParam, TEXT("MutateInoutRefs return should reflect as FIntProperty")));
		if (InoutCountParam == nullptr || InoutLabelParam == nullptr || InoutLocationParam == nullptr || InoutReturnParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(InoutCountParam->HasAllPropertyFlags(CPF_OutParm | CPF_ReferenceParm),
			TEXT("int &inout should carry out/reference flags")));
		ASSERT_THAT(IsFalse(InoutCountParam->HasAnyPropertyFlags(CPF_ConstParm | CPF_ReturnParm),
			TEXT("int &inout should not carry const or return flags")));
		ASSERT_THAT(IsTrue(InoutLabelParam->HasAllPropertyFlags(CPF_OutParm | CPF_ReferenceParm),
			TEXT("FString &inout should carry out/reference flags")));
		ASSERT_THAT(IsTrue(InoutLocationParam->HasAllPropertyFlags(CPF_OutParm | CPF_ReferenceParm),
			TEXT("FVector &inout should carry out/reference flags")));
		ASSERT_THAT(IsTrue(InoutReturnParam->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("MutateInoutRefs return should carry CPF_ReturnParm")));

		AActor* Actor=Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("reference-direction actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedParameterLayoutCall ReadInvoker(*TestRunner, Actor, TEXT("ReadConstRefs"));
		ASSERT_THAT(IsTrue(ReadInvoker.IsValid(), TEXT("ReadConstRefs should be invokable through reflection")));
		if (!ReadInvoker.IsValid())
		{
			return;
		}
		ReadInvoker.AddParam<int32>(30);
		ReadInvoker.AddParam<FString>(FString(TEXT("Input")));
		ReadInvoker.AddParam<FVector>(FVector(7.0, 8.0, 9.0));
		ASSERT_THAT(AreEqual(42, ReadInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("const reference inputs should execute and return computed result")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastReadScore"), 42,
			TEXT("const reference call should update int state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastLabel"), FString(TEXT("Input")),
			TEXT("const FString &in should round-trip into script state"))));
		FVector LastVector = FVector::ZeroVector;
		ASSERT_THAT(IsTrue(GetStructByPath<FVector>(*TestRunner, Actor, TEXT("LastVector"), LastVector),
			TEXT("LastVector should be readable after const reference call")));
		ASSERT_THAT(IsTrue(LastVector.Equals(FVector(7.0, 8.0, 9.0), 0.001),
			TEXT("const FVector &in should round-trip into script state")));

		FReflectedParameterLayoutCall OutInvoker(*TestRunner, Actor, TEXT("FillOutRefs"));
		ASSERT_THAT(IsTrue(OutInvoker.IsValid(), TEXT("FillOutRefs should be invokable through reflection")));
		if (!OutInvoker.IsValid())
		{
			return;
		}
		FProperty* OutCountProperty = nullptr;
		void* OutCountSlot = nullptr;
		FProperty* OutLabelProperty = nullptr;
		void* OutLabelSlot = nullptr;
		FProperty* OutLocationProperty = nullptr;
		void* OutLocationSlot = nullptr;
		ASSERT_THAT(IsTrue(OutInvoker.AddParamSlot(OutCountProperty, OutCountSlot), TEXT("FillOutRefs should expose int &out slot")));
		ASSERT_THAT(IsTrue(OutInvoker.AddParamSlot(OutLabelProperty, OutLabelSlot), TEXT("FillOutRefs should expose FString &out slot")));
		ASSERT_THAT(IsTrue(OutInvoker.AddParamSlot(OutLocationProperty, OutLocationSlot), TEXT("FillOutRefs should expose FVector &out slot")));
		FIntProperty* OutCountSlotProperty = CastField<FIntProperty>(OutCountProperty);
		FStrProperty* OutLabelSlotProperty = CastField<FStrProperty>(OutLabelProperty);
		FStructProperty* OutLocationSlotProperty = CastField<FStructProperty>(OutLocationProperty);
		ASSERT_THAT(IsNotNull(OutCountSlotProperty, TEXT("FillOutRefs int &out slot should be FIntProperty")));
		ASSERT_THAT(IsNotNull(OutLabelSlotProperty, TEXT("FillOutRefs FString &out slot should be FStrProperty")));
		ASSERT_THAT(IsNotNull(OutLocationSlotProperty, TEXT("FillOutRefs FVector &out slot should be FStructProperty")));
		if (OutCountSlot == nullptr || OutLabelSlot == nullptr || OutLocationSlot == nullptr
			|| OutCountSlotProperty == nullptr || OutLabelSlotProperty == nullptr || OutLocationSlotProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(OutInvoker.Call(), TEXT("FillOutRefs should write all reflected out parameters")));
		ASSERT_THAT(AreEqual(42, OutCountSlotProperty->GetPropertyValue(OutCountSlot),
			TEXT("int &out should write the caller buffer")));
		ASSERT_THAT(AreEqual(FString(TEXT("OutLabel")), OutLabelSlotProperty->GetPropertyValue(OutLabelSlot),
			TEXT("FString &out should write the caller buffer")));
		const FVector& OutLocationValue = *static_cast<const FVector*>(OutLocationSlot);
		ASSERT_THAT(IsTrue(OutLocationValue.Equals(FVector(4.0, 5.0, 6.0), 0.001),
			TEXT("FVector &out should write the caller buffer")));

		FReflectedParameterLayoutCall InoutInvoker(*TestRunner, Actor, TEXT("MutateInoutRefs"));
		ASSERT_THAT(IsTrue(InoutInvoker.IsValid(), TEXT("MutateInoutRefs should be invokable through reflection")));
		if (!InoutInvoker.IsValid())
		{
			return;
		}
		FProperty* InoutCountProperty = nullptr;
		void* InoutCountSlot = nullptr;
		FProperty* InoutLabelProperty = nullptr;
		void* InoutLabelSlot = nullptr;
		FProperty* InoutLocationProperty = nullptr;
		void* InoutLocationSlot = nullptr;
		ASSERT_THAT(IsTrue(InoutInvoker.AddParamSlot(InoutCountProperty, InoutCountSlot), TEXT("MutateInoutRefs should expose int &inout slot")));
		ASSERT_THAT(IsTrue(InoutInvoker.AddParamSlot(InoutLabelProperty, InoutLabelSlot), TEXT("MutateInoutRefs should expose FString &inout slot")));
		ASSERT_THAT(IsTrue(InoutInvoker.AddParamSlot(InoutLocationProperty, InoutLocationSlot), TEXT("MutateInoutRefs should expose FVector &inout slot")));
		FIntProperty* InoutCountSlotProperty = CastField<FIntProperty>(InoutCountProperty);
		FStrProperty* InoutLabelSlotProperty = CastField<FStrProperty>(InoutLabelProperty);
		FStructProperty* InoutLocationSlotProperty = CastField<FStructProperty>(InoutLocationProperty);
		ASSERT_THAT(IsNotNull(InoutCountSlotProperty, TEXT("MutateInoutRefs int &inout slot should be FIntProperty")));
		ASSERT_THAT(IsNotNull(InoutLabelSlotProperty, TEXT("MutateInoutRefs FString &inout slot should be FStrProperty")));
		ASSERT_THAT(IsNotNull(InoutLocationSlotProperty, TEXT("MutateInoutRefs FVector &inout slot should be FStructProperty")));
		if (InoutCountSlot == nullptr || InoutLabelSlot == nullptr || InoutLocationSlot == nullptr
			|| InoutCountSlotProperty == nullptr || InoutLabelSlotProperty == nullptr || InoutLocationSlotProperty == nullptr)
		{
			return;
		}
		InoutCountSlotProperty->SetPropertyValue(InoutCountSlot, 10);
		InoutLabelSlotProperty->SetPropertyValue(InoutLabelSlot, FString(TEXT("InLabel")));
		*static_cast<FVector*>(InoutLocationSlot) = FVector(1.0, 2.0, 3.0);
		ASSERT_THAT(AreEqual(37, InoutInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("inout reference UFUNCTION should return from mutated state")));
		ASSERT_THAT(AreEqual(15, InoutCountSlotProperty->GetPropertyValue(InoutCountSlot),
			TEXT("int &inout should mutate the caller buffer")));
		ASSERT_THAT(AreEqual(FString(TEXT("InLabel|Mutated")), InoutLabelSlotProperty->GetPropertyValue(InoutLabelSlot),
			TEXT("FString &inout should mutate the caller buffer")));
		const FVector& InoutLocationValue = *static_cast<const FVector*>(InoutLocationSlot);
		ASSERT_THAT(IsTrue(InoutLocationValue.Equals(FVector(3.0, 5.0, 7.0), 0.001),
			TEXT("FVector &inout should mutate the caller buffer")));
		ASSERT_THAT(IsTrue(VerifyByPath<FBoolProperty, bool>(*TestRunner, Actor, TEXT("bInoutSawOriginal"), true,
			TEXT("inout UFUNCTION should read caller-provided values before mutation"))));
	}
};
}
#endif
