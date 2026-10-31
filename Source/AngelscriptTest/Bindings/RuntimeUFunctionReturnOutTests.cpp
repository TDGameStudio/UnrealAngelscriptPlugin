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
namespace AngelscriptUFunctionReturnOutTests
{
    struct FUFunctionReturnOutFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-return-out")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction return-out script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionReturnOut_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction return-out Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASUFunctionReturnOut_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction return-out World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction return-out GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionReturnOutFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    // Own initialized UE parameter storage for both value inputs and output slots.
    struct FReflectedReturnOutCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedReturnOutCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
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
    bool HasAllFunctionFlags(const UFunction* Function,EFunctionFlags Flags){return Function&&Function->HasAllFunctionFlags(Flags);}
    bool VerifyPayloadStructValue(FAutomationTestBase& Test,const FStructProperty& Property,const void* Address,int32 Count,const FString& Label,const TCHAR* Prefix)
    {
        const auto* CountProperty=FindFProperty<FIntProperty>(Property.Struct,TEXT("Count"));
        const auto* LabelProperty=FindFProperty<FStrProperty>(Property.Struct,TEXT("Label"));
        if(!Test.TestNotNull(TEXT("payload struct should expose Count"),CountProperty)||!Test.TestNotNull(TEXT("payload struct should expose Label"),LabelProperty))return false;
        return Test.TestEqual(*FString::Printf(TEXT("%s Count should match"),Prefix),CountProperty->GetPropertyValue_InContainer(Address),Count)
            &&Test.TestEqual(*FString::Printf(TEXT("%s Label should match"),Prefix),LabelProperty->GetPropertyValue_InContainer(Address),Label);
    }
TEST_CLASS_WITH_FLAGS(UFunctionReturnOut,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::BlueprintPureOutOnlyAndInoutRuntimeMatrix.
	TEST_METHOD(BlueprintPureOutOnlyAndInoutRuntimeMatrix)
	{

		const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionPureOutActor : AActor
			{
				UPROPERTY()
				int StoredValue = 17;

				UPROPERTY()
				FString StoredLabel = "Base";

				UFUNCTION(BlueprintPure, Category="Coverage|PureOut", meta=(DisplayName="Fill Pure Out"))
				void FillPureOut(int Seed, int&out OutValue, FString&out OutLabel) const
				{
					OutValue = StoredValue + Seed;
					OutLabel = StoredLabel + ":" + Seed;
				}

				UFUNCTION(BlueprintPure, Category="Coverage|PureOut")
				void MutatePureInout(int&inout Value, FString&inout Label) const
				{
					Value += StoredValue;
					Label = Label + ":" + StoredLabel;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|PureOut")
				int DispatchPureOutMatrix()
				{
					int OutValue = 0;
					FString OutLabel;
					FillPureOut(5, OutValue, OutLabel);

					int InOutValue = 3;
					FString InOutLabel = "Input";
					MutatePureInout(InOutValue, InOutLabel);
					StoredLabel = OutLabel + "|" + InOutLabel;
					return OutValue + InOutValue + StoredLabel.Len();
				}
			}
			)AS");
		FUFunctionReturnOutFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionPureOutOnlyInout.as"),TEXT("ACoverageUFunctionPureOutActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionPureOutActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("BlueprintPure out-only actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* FillPureOut = FindFunctionForTest(ScriptClass, TEXT("FillPureOut"));
		UFunction* MutatePureInout = FindFunctionForTest(ScriptClass, TEXT("MutatePureInout"));
		UFunction* DispatchPureOutMatrix = FindFunctionForTest(ScriptClass, TEXT("DispatchPureOutMatrix"));
		ASSERT_THAT(IsNotNull(FillPureOut, TEXT("FillPureOut should be generated")));
		ASSERT_THAT(IsNotNull(MutatePureInout, TEXT("MutatePureInout should be generated")));
		ASSERT_THAT(IsNotNull(DispatchPureOutMatrix, TEXT("DispatchPureOutMatrix should be generated")));
		if (FillPureOut == nullptr || MutatePureInout == nullptr || DispatchPureOutMatrix == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(FillPureOut, FUNC_BlueprintCallable | FUNC_BlueprintPure | FUNC_Const | FUNC_HasOutParms),
			TEXT("BlueprintPure void function with out params should carry callable/pure/const/out flags")));
		ASSERT_THAT(IsTrue(HasAllFunctionFlags(MutatePureInout, FUNC_BlueprintCallable | FUNC_BlueprintPure | FUNC_Const | FUNC_HasOutParms),
			TEXT("BlueprintPure void function with inout params should carry callable/pure/const/out flags")));
		ASSERT_THAT(AreEqual(FString(TEXT("Fill Pure Out")), FillPureOut->GetMetaData(TEXT("DisplayName")),
			TEXT("pure out-only DisplayName metadata should round-trip")));
		ASSERT_THAT(IsNull(FillPureOut->GetReturnProperty(),
			TEXT("pure out-only void function should not expose a return property")));
		ASSERT_THAT(IsNull(MutatePureInout->GetReturnProperty(),
			TEXT("pure inout void function should not expose a return property")));

		FIntProperty* SeedParam = CastField<FIntProperty>(FindParameterForTest(FillPureOut, TEXT("Seed")));
		FIntProperty* OutValueParam = CastField<FIntProperty>(FindParameterForTest(FillPureOut, TEXT("OutValue")));
		FStrProperty* OutLabelParam = CastField<FStrProperty>(FindParameterForTest(FillPureOut, TEXT("OutLabel")));
		FIntProperty* InoutValueParam = CastField<FIntProperty>(FindParameterForTest(MutatePureInout, TEXT("Value")));
		FStrProperty* InoutLabelParam = CastField<FStrProperty>(FindParameterForTest(MutatePureInout, TEXT("Label")));
		ASSERT_THAT(IsNotNull(SeedParam, TEXT("pure out-only seed parameter should reflect")));
		ASSERT_THAT(IsNotNull(OutValueParam, TEXT("pure out-only int output should reflect")));
		ASSERT_THAT(IsNotNull(OutLabelParam, TEXT("pure out-only string output should reflect")));
		ASSERT_THAT(IsNotNull(InoutValueParam, TEXT("pure inout int parameter should reflect")));
		ASSERT_THAT(IsNotNull(InoutLabelParam, TEXT("pure inout string parameter should reflect")));
		if (SeedParam == nullptr || OutValueParam == nullptr || OutLabelParam == nullptr
			|| InoutValueParam == nullptr || InoutLabelParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsFalse(SeedParam->HasAnyPropertyFlags(CPF_OutParm | CPF_ReturnParm),
			TEXT("pure out-only seed should remain a regular input parameter")));
		ASSERT_THAT(IsTrue(OutValueParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("pure out-only int output should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(OutValueParam->HasAnyPropertyFlags(CPF_ReferenceParm | CPF_ConstParm),
			TEXT("pure out-only int output should not carry reference or const flags")));
		ASSERT_THAT(IsTrue(OutLabelParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("pure out-only string output should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(OutLabelParam->HasAnyPropertyFlags(CPF_ReferenceParm | CPF_ConstParm),
			TEXT("pure out-only string output should not carry reference or const flags")));
		ASSERT_THAT(IsTrue(InoutValueParam->HasAllPropertyFlags(CPF_OutParm | CPF_ReferenceParm),
			TEXT("pure int &inout parameter should carry out/reference flags")));
		ASSERT_THAT(IsTrue(InoutLabelParam->HasAllPropertyFlags(CPF_OutParm | CPF_ReferenceParm),
			TEXT("pure FString &inout parameter should carry out/reference flags")));
		ASSERT_THAT(IsFalse(InoutValueParam->HasAnyPropertyFlags(CPF_ConstParm),
			TEXT("pure int &inout parameter should not carry const flags")));
		ASSERT_THAT(IsFalse(InoutLabelParam->HasAnyPropertyFlags(CPF_ConstParm),
			TEXT("pure FString &inout parameter should not carry const flags")));

		AActor* Actor=Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("BlueprintPure out-only actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedReturnOutCall FillInvoker(*TestRunner, Actor, TEXT("FillPureOut"));
		ASSERT_THAT(IsTrue(FillInvoker.IsValid(), TEXT("FillPureOut should be reflectively invokable")));
		if (!FillInvoker.IsValid())
		{
			return;
		}
		FillInvoker.AddParam<int32>(8);
		FProperty* OutValueProperty = nullptr;
		void* OutValueSlot = nullptr;
		FProperty* OutLabelProperty = nullptr;
		void* OutLabelSlot = nullptr;
		ASSERT_THAT(IsTrue(FillInvoker.AddParamSlot(OutValueProperty, OutValueSlot), TEXT("FillPureOut should expose int out slot")));
		ASSERT_THAT(IsTrue(FillInvoker.AddParamSlot(OutLabelProperty, OutLabelSlot), TEXT("FillPureOut should expose FString out slot")));
		FIntProperty* RuntimeOutValue = CastField<FIntProperty>(OutValueProperty);
		FStrProperty* RuntimeOutLabel = CastField<FStrProperty>(OutLabelProperty);
		ASSERT_THAT(IsNotNull(RuntimeOutValue, TEXT("FillPureOut int out slot should be FIntProperty")));
		ASSERT_THAT(IsNotNull(RuntimeOutLabel, TEXT("FillPureOut FString out slot should be FStrProperty")));
		if (OutValueSlot == nullptr || OutLabelSlot == nullptr || RuntimeOutValue == nullptr || RuntimeOutLabel == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(FillInvoker.Call(), TEXT("FillPureOut should execute through reflection")));
		ASSERT_THAT(AreEqual(25, RuntimeOutValue->GetPropertyValue(OutValueSlot),
			TEXT("FillPureOut should write int output")));
		ASSERT_THAT(AreEqual(FString(TEXT("Base:8")), RuntimeOutLabel->GetPropertyValue(OutLabelSlot),
			TEXT("FillPureOut should write FString output")));

		FReflectedReturnOutCall InoutInvoker(*TestRunner, Actor, TEXT("MutatePureInout"));
		ASSERT_THAT(IsTrue(InoutInvoker.IsValid(), TEXT("MutatePureInout should be reflectively invokable")));
		if (!InoutInvoker.IsValid())
		{
			return;
		}
		FProperty* InoutValueProperty = nullptr;
		void* InoutValueSlot = nullptr;
		FProperty* InoutLabelProperty = nullptr;
		void* InoutLabelSlot = nullptr;
		ASSERT_THAT(IsTrue(InoutInvoker.AddParamSlot(InoutValueProperty, InoutValueSlot),
			TEXT("MutatePureInout should expose int inout slot")));
		ASSERT_THAT(IsTrue(InoutInvoker.AddParamSlot(InoutLabelProperty, InoutLabelSlot),
			TEXT("MutatePureInout should expose FString inout slot")));
		FIntProperty* RuntimeInoutValue = CastField<FIntProperty>(InoutValueProperty);
		FStrProperty* RuntimeInoutLabel = CastField<FStrProperty>(InoutLabelProperty);
		ASSERT_THAT(IsNotNull(RuntimeInoutValue, TEXT("MutatePureInout int slot should be FIntProperty")));
		ASSERT_THAT(IsNotNull(RuntimeInoutLabel, TEXT("MutatePureInout FString slot should be FStrProperty")));
		if (InoutValueSlot == nullptr || InoutLabelSlot == nullptr || RuntimeInoutValue == nullptr || RuntimeInoutLabel == nullptr)
		{
			return;
		}
		RuntimeInoutValue->SetPropertyValue(InoutValueSlot, 4);
		RuntimeInoutLabel->SetPropertyValue(InoutLabelSlot, FString(TEXT("Seed")));
		ASSERT_THAT(IsTrue(InoutInvoker.Call(), TEXT("MutatePureInout should execute through reflection")));
		ASSERT_THAT(AreEqual(21, RuntimeInoutValue->GetPropertyValue(InoutValueSlot),
			TEXT("MutatePureInout should mutate int caller buffer")));
		ASSERT_THAT(AreEqual(FString(TEXT("Seed:Base")), RuntimeInoutLabel->GetPropertyValue(InoutLabelSlot),
			TEXT("MutatePureInout should mutate FString caller buffer")));

		FReflectedReturnOutCall DispatchInvoker(*TestRunner, Actor, TEXT("DispatchPureOutMatrix"));
		ASSERT_THAT(IsTrue(DispatchInvoker.IsValid(), TEXT("DispatchPureOutMatrix should be reflectively invokable")));
		if (!DispatchInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(59, DispatchInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("pure out/inout dispatcher should combine outputs and mutated values")));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("StoredLabel"),
			FString(TEXT("Base:5|Input:Base")), TEXT("pure out/inout dispatcher should store composed labels"))));
	}

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::ReturnAndOutParameterPermutationMatrix.
	TEST_METHOD(ReturnAndOutParameterPermutationMatrix)
	{

		const FString ScriptSource=TEXT(R"AS(
			USTRUCT(BlueprintType)
			struct FUFunctionReturnOutPayload
			{
				UPROPERTY()
				int Count = 0;

				UPROPERTY()
				FString Label;
			}

			UCLASS()
			class ACoverageUFunctionReturnOutActor : AActor
			{
				UPROPERTY()
				int LastScore = 0;

				UPROPERTY()
				FString LastLabel;

				UFUNCTION(BlueprintCallable, Category="Coverage|ReturnOut")
				int ReturnAndWritePrimitiveOuts(int BaseValue, int&out OutInt, bool&out bOutBool, FString&out OutLabel)
				{
					OutInt = BaseValue + 10;
					bOutBool = BaseValue > 0;
					OutLabel = "PrimitiveOut";
					LastScore = BaseValue + OutInt + (bOutBool ? 1 : 0) + OutLabel.Len();
					LastLabel = OutLabel;
					return LastScore;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|ReturnOut")
				FUFunctionReturnOutPayload ReturnStructAndWriteMixedOuts(int BaseValue, FUFunctionReturnOutPayload&out OutPayload, FVector&out OutLocation, int&inout InOutScore)
				{
					OutPayload.Count = BaseValue + 20;
					OutPayload.Label = "OutPayload";
					OutLocation = FVector(BaseValue, BaseValue + 1, BaseValue + 2);
					InOutScore += OutPayload.Count + int(OutLocation.X);

					FUFunctionReturnOutPayload ReturnPayload;
					ReturnPayload.Count = InOutScore;
					ReturnPayload.Label = "ReturnPayload";
					LastScore = InOutScore;
					LastLabel = ReturnPayload.Label;
					return ReturnPayload;
				}
			}
			)AS");
		FUFunctionReturnOutFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionReturnOutPermutations.as"),TEXT("ACoverageUFunctionReturnOutActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionReturnOutActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("return/out permutation actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* ReturnAndWritePrimitiveOuts = FindFunctionForTest(ScriptClass, TEXT("ReturnAndWritePrimitiveOuts"));
		UFunction* ReturnStructAndWriteMixedOuts = FindFunctionForTest(ScriptClass, TEXT("ReturnStructAndWriteMixedOuts"));
		ASSERT_THAT(IsNotNull(ReturnAndWritePrimitiveOuts, TEXT("primitive return/out UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReturnStructAndWriteMixedOuts, TEXT("struct return/mixed out UFUNCTION should be generated")));
		if (ReturnAndWritePrimitiveOuts == nullptr || ReturnStructAndWriteMixedOuts == nullptr)
		{
			return;
		}

		FIntProperty* PrimitiveBaseParam = CastField<FIntProperty>(FindParameterForTest(ReturnAndWritePrimitiveOuts, TEXT("BaseValue")));
		FIntProperty* PrimitiveOutIntParam = CastField<FIntProperty>(FindParameterForTest(ReturnAndWritePrimitiveOuts, TEXT("OutInt")));
		FBoolProperty* PrimitiveOutBoolParam = CastField<FBoolProperty>(FindParameterForTest(ReturnAndWritePrimitiveOuts, TEXT("bOutBool")));
		FStrProperty* PrimitiveOutLabelParam = CastField<FStrProperty>(FindParameterForTest(ReturnAndWritePrimitiveOuts, TEXT("OutLabel")));
		FIntProperty* PrimitiveReturnParam = CastField<FIntProperty>(FindParameterForTest(ReturnAndWritePrimitiveOuts, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(PrimitiveBaseParam, TEXT("primitive permutation input should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(PrimitiveOutIntParam, TEXT("primitive permutation int out should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(PrimitiveOutBoolParam, TEXT("primitive permutation bool out should reflect as FBoolProperty")));
		ASSERT_THAT(IsNotNull(PrimitiveOutLabelParam, TEXT("primitive permutation FString out should reflect as FStrProperty")));
		ASSERT_THAT(IsNotNull(PrimitiveReturnParam, TEXT("primitive permutation return should reflect as FIntProperty")));
		if (PrimitiveBaseParam == nullptr || PrimitiveOutIntParam == nullptr || PrimitiveOutBoolParam == nullptr
			|| PrimitiveOutLabelParam == nullptr || PrimitiveReturnParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsFalse(PrimitiveBaseParam->HasAnyPropertyFlags(CPF_OutParm | CPF_ReturnParm),
			TEXT("primitive permutation input should remain plain input")));
		ASSERT_THAT(IsTrue(PrimitiveOutIntParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("primitive int out should carry CPF_OutParm")));
		ASSERT_THAT(IsTrue(PrimitiveOutBoolParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("primitive bool out should carry CPF_OutParm")));
		ASSERT_THAT(IsTrue(PrimitiveOutLabelParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("primitive FString out should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(PrimitiveOutLabelParam->HasAnyPropertyFlags(CPF_ConstParm),
			TEXT("FString &out should not carry CPF_ConstParm")));
		ASSERT_THAT(IsTrue(PrimitiveReturnParam->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("primitive return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(ReturnAndWritePrimitiveOuts->HasAnyFunctionFlags(FUNC_HasOutParms),
			TEXT("primitive return/out function should carry FUNC_HasOutParms")));

		FIntProperty* StructBaseParam = CastField<FIntProperty>(FindParameterForTest(ReturnStructAndWriteMixedOuts, TEXT("BaseValue")));
		FStructProperty* StructOutPayloadParam = CastField<FStructProperty>(FindParameterForTest(ReturnStructAndWriteMixedOuts, TEXT("OutPayload")));
		FStructProperty* StructOutLocationParam = CastField<FStructProperty>(FindParameterForTest(ReturnStructAndWriteMixedOuts, TEXT("OutLocation")));
		FIntProperty* StructInOutScoreParam = CastField<FIntProperty>(FindParameterForTest(ReturnStructAndWriteMixedOuts, TEXT("InOutScore")));
		FStructProperty* StructReturnParam = CastField<FStructProperty>(FindParameterForTest(ReturnStructAndWriteMixedOuts, TEXT("ReturnValue")));
		ASSERT_THAT(IsNotNull(StructBaseParam, TEXT("struct permutation input should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(StructOutPayloadParam, TEXT("AS USTRUCT out should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(StructOutLocationParam, TEXT("FVector out should reflect as FStructProperty")));
		ASSERT_THAT(IsNotNull(StructInOutScoreParam, TEXT("int inout should reflect as FIntProperty")));
		ASSERT_THAT(IsNotNull(StructReturnParam, TEXT("AS USTRUCT return should reflect as FStructProperty")));
		if (StructBaseParam == nullptr || StructOutPayloadParam == nullptr || StructOutLocationParam == nullptr
			|| StructInOutScoreParam == nullptr || StructReturnParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(StructOutPayloadParam->Struct.Get(), StructReturnParam->Struct.Get(),
			TEXT("AS USTRUCT out and return should share generated struct type")));
		ASSERT_THAT(AreEqual(TBaseStructure<FVector>::Get(), StructOutLocationParam->Struct.Get(),
			TEXT("FVector out parameter should preserve native FVector struct type")));
		ASSERT_THAT(IsTrue(StructOutPayloadParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("AS USTRUCT &out should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(StructOutPayloadParam->HasAnyPropertyFlags(CPF_ConstParm),
			TEXT("AS USTRUCT &out should not carry CPF_ConstParm")));
		ASSERT_THAT(IsTrue(StructOutLocationParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("FVector &out should carry CPF_OutParm")));
		ASSERT_THAT(IsTrue(StructInOutScoreParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("int &inout should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(StructInOutScoreParam->HasAnyPropertyFlags(CPF_ConstParm),
			TEXT("int &inout should not carry CPF_ConstParm")));
		ASSERT_THAT(IsTrue(StructReturnParam->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("AS USTRUCT return should carry CPF_ReturnParm")));
		ASSERT_THAT(IsTrue(ReturnStructAndWriteMixedOuts->HasAnyFunctionFlags(FUNC_HasOutParms),
			TEXT("struct return/out function should carry FUNC_HasOutParms")));

		AActor* Actor=Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("return/out permutation actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedReturnOutCall PrimitiveInvoker(*TestRunner, Actor, TEXT("ReturnAndWritePrimitiveOuts"));
		ASSERT_THAT(IsTrue(PrimitiveInvoker.IsValid(), TEXT("ReturnAndWritePrimitiveOuts should be invokable")));
		if (!PrimitiveInvoker.IsValid())
		{
			return;
		}
		PrimitiveInvoker.AddParam<int32>(21);
		FProperty* OutIntSlotProperty = nullptr;
		void* OutIntSlot = nullptr;
		FProperty* OutBoolSlotProperty = nullptr;
		void* OutBoolSlot = nullptr;
		FProperty* OutLabelSlotProperty = nullptr;
		void* OutLabelSlot = nullptr;
		ASSERT_THAT(IsTrue(PrimitiveInvoker.AddParamSlot(OutIntSlotProperty, OutIntSlot),
			TEXT("ReturnAndWritePrimitiveOuts should expose int out slot")));
		ASSERT_THAT(IsTrue(PrimitiveInvoker.AddParamSlot(OutBoolSlotProperty, OutBoolSlot),
			TEXT("ReturnAndWritePrimitiveOuts should expose bool out slot")));
		ASSERT_THAT(IsTrue(PrimitiveInvoker.AddParamSlot(OutLabelSlotProperty, OutLabelSlot),
			TEXT("ReturnAndWritePrimitiveOuts should expose FString out slot")));
		FIntProperty* RuntimeOutIntParam = CastField<FIntProperty>(OutIntSlotProperty);
		FBoolProperty* RuntimeOutBoolParam = CastField<FBoolProperty>(OutBoolSlotProperty);
		FStrProperty* RuntimeOutLabelParam = CastField<FStrProperty>(OutLabelSlotProperty);
		ASSERT_THAT(IsNotNull(RuntimeOutIntParam, TEXT("runtime primitive int out slot should be FIntProperty")));
		ASSERT_THAT(IsNotNull(RuntimeOutBoolParam, TEXT("runtime primitive bool out slot should be FBoolProperty")));
		ASSERT_THAT(IsNotNull(RuntimeOutLabelParam, TEXT("runtime primitive FString out slot should be FStrProperty")));
		if (OutIntSlot == nullptr || OutBoolSlot == nullptr || OutLabelSlot == nullptr
			|| RuntimeOutIntParam == nullptr || RuntimeOutBoolParam == nullptr || RuntimeOutLabelParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(65, PrimitiveInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("primitive return/out permutation should return computed score")));
		ASSERT_THAT(AreEqual(31, RuntimeOutIntParam->GetPropertyValue(OutIntSlot),
			TEXT("primitive int out should be written")));
		ASSERT_THAT(IsTrue(RuntimeOutBoolParam->GetPropertyValue(OutBoolSlot),
			TEXT("primitive bool out should be written")));
		ASSERT_THAT(AreEqual(FString(TEXT("PrimitiveOut")), RuntimeOutLabelParam->GetPropertyValue(OutLabelSlot),
			TEXT("primitive FString out should be written")));

		FReflectedReturnOutCall StructInvoker(*TestRunner, Actor, TEXT("ReturnStructAndWriteMixedOuts"));
		ASSERT_THAT(IsTrue(StructInvoker.IsValid(), TEXT("ReturnStructAndWriteMixedOuts should be invokable")));
		if (!StructInvoker.IsValid())
		{
			return;
		}
		StructInvoker.AddParam<int32>(12);
		FProperty* OutPayloadSlotProperty = nullptr;
		void* OutPayloadSlot = nullptr;
		FProperty* OutLocationSlotProperty = nullptr;
		void* OutLocationSlot = nullptr;
		FProperty* InOutScoreSlotProperty = nullptr;
		void* InOutScoreSlot = nullptr;
		ASSERT_THAT(IsTrue(StructInvoker.AddParamSlot(OutPayloadSlotProperty, OutPayloadSlot),
			TEXT("ReturnStructAndWriteMixedOuts should expose AS USTRUCT out slot")));
		ASSERT_THAT(IsTrue(StructInvoker.AddParamSlot(OutLocationSlotProperty, OutLocationSlot),
			TEXT("ReturnStructAndWriteMixedOuts should expose FVector out slot")));
		ASSERT_THAT(IsTrue(StructInvoker.AddParamSlot(InOutScoreSlotProperty, InOutScoreSlot),
			TEXT("ReturnStructAndWriteMixedOuts should expose int inout slot")));
		FStructProperty* RuntimeOutPayloadParam = CastField<FStructProperty>(OutPayloadSlotProperty);
		FStructProperty* RuntimeOutLocationParam = CastField<FStructProperty>(OutLocationSlotProperty);
		FIntProperty* RuntimeInOutScoreParam = CastField<FIntProperty>(InOutScoreSlotProperty);
		ASSERT_THAT(IsNotNull(RuntimeOutPayloadParam, TEXT("runtime AS USTRUCT out slot should be FStructProperty")));
		ASSERT_THAT(IsNotNull(RuntimeOutLocationParam, TEXT("runtime FVector out slot should be FStructProperty")));
		ASSERT_THAT(IsNotNull(RuntimeInOutScoreParam, TEXT("runtime int inout slot should be FIntProperty")));
		if (OutPayloadSlot == nullptr || OutLocationSlot == nullptr || InOutScoreSlot == nullptr
			|| RuntimeOutPayloadParam == nullptr || RuntimeOutLocationParam == nullptr || RuntimeInOutScoreParam == nullptr)
		{
			return;
		}
		RuntimeInOutScoreParam->SetPropertyValue(InOutScoreSlot, -2);
		ASSERT_THAT(IsTrue(StructInvoker.Call(), TEXT("ReturnStructAndWriteMixedOuts should execute")));
		void* ReturnPayloadSlot = StructReturnParam->ContainerPtrToValuePtr<void>(StructInvoker.GetParamsMemory());
		ASSERT_THAT(IsNotNull(ReturnPayloadSlot, TEXT("struct return payload slot should be readable")));
		if (ReturnPayloadSlot == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(VerifyPayloadStructValue(*TestRunner, *RuntimeOutPayloadParam, OutPayloadSlot, 32, FString(TEXT("OutPayload")),
			TEXT("mixed out payload"))));
		const FVector& OutLocationValue = *static_cast<const FVector*>(OutLocationSlot);
		ASSERT_THAT(IsTrue(OutLocationValue.Equals(FVector(12.0, 13.0, 14.0), 0.001),
			TEXT("mixed FVector out should be written")));
		ASSERT_THAT(AreEqual(42, RuntimeInOutScoreParam->GetPropertyValue(InOutScoreSlot),
			TEXT("mixed int inout should be updated")));
		ASSERT_THAT(IsTrue(VerifyPayloadStructValue(*TestRunner, *StructReturnParam, ReturnPayloadSlot, 42, FString(TEXT("ReturnPayload")),
			TEXT("mixed return payload"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastScore"), 42,
			TEXT("return/out permutation should update int state"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastLabel"), FString(TEXT("ReturnPayload")),
			TEXT("return/out permutation should update string state"))));
	}
};
}
#endif
