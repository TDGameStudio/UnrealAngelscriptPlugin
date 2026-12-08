#include "CQTest.h"
#include "Core/AngelscriptEngine.h"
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
namespace AngelscriptUFunctionParameterTests
{
    struct FUFunctionParameterFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-parameters")/Id);
        FAngelscriptEngine Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction parameter script"); return false; }
            FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionParameters_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction parameter Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASUFunctionParameters_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction parameter World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction parameter GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionParameterFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    // Own initialized UE parameter storage for both value inputs and output slots.
    struct FReflectedParameterCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedParameterCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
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
    struct FRuntimeCompileFailureSummary
    {
        bool bFailed=false;
        FString Diagnostic;
    };
    bool CompileSummaryHasErrorContaining(const FRuntimeCompileFailureSummary& Summary,const TCHAR* ExpectedFragment)
    {
        return Summary.bFailed&&Summary.Diagnostic.Contains(ExpectedFragment);
    }

TEST_CLASS_WITH_FLAGS(UFunctionParameters,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::UParamDisplayNameAndRefMatrix.
    TEST_METHOD(UParamDisplayNameAndRefMatrix)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionParamRefActor : AActor
			{
				UPROPERTY()
				int LastResult = 0;

				UPROPERTY()
				FString LastOutput;

				UFUNCTION(BlueprintCallable, Category="Coverage|ParamRef")
				int ProcessWithOutParam(int Input, int Scale, int& Adjusted)
				{
					Adjusted = Input * Scale;
					LastResult = Adjusted + 2;
					return LastResult;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|ParamRef")
				void SplitWithRefs(int Source, int& Left, int& Right)
				{
					Left = FMath::IntegerDivisionTrunc(Source, 2);
					Right = Source - Left;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|ParamRef")
				void TransformString(const FString& Input, FString& Output)
				{
					Output = Input + ":processed";
					LastOutput = Output;
				}
			}
			)AS");
        FUFunctionParameterFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionParamRefMatrix.as"),TEXT("ACoverageUFunctionParamRefActor"));
        if(!Started) TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Actor->GetClass():nullptr;

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("parameter/ref UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* ProcessWithOutParam = FindFunctionForTest(ScriptClass, TEXT("ProcessWithOutParam"));
		UFunction* SplitWithRefs = FindFunctionForTest(ScriptClass, TEXT("SplitWithRefs"));
		UFunction* TransformString = FindFunctionForTest(ScriptClass, TEXT("TransformString"));
		ASSERT_THAT(IsNotNull(ProcessWithOutParam, TEXT("ProcessWithOutParam should be generated")));
		ASSERT_THAT(IsNotNull(SplitWithRefs, TEXT("SplitWithRefs should be generated")));
		ASSERT_THAT(IsNotNull(TransformString, TEXT("TransformString should be generated")));
		if (ProcessWithOutParam == nullptr || SplitWithRefs == nullptr || TransformString == nullptr)
		{
			return;
		}

		const TArray<FProperty*> ProcessParams = GetOrderedParameters(ProcessWithOutParam);
		ASSERT_THAT(AreEqual(3, ProcessParams.Num(), TEXT("ProcessWithOutParam should expose three parameters in declaration order")));
		ASSERT_THAT(AreEqual(FString(), GetParameterDisplayName(ProcessParams.IsValidIndex(0) ? ProcessParams[0] : nullptr),
			TEXT("plain parameter should not synthesize DisplayName metadata")));
		ASSERT_THAT(IsTrue(ProcessParams.IsValidIndex(2) && ProcessParams[2]->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("int & parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(ProcessParams.IsValidIndex(2) && ProcessParams[2]->HasAnyPropertyFlags(CPF_ReferenceParm),
			TEXT("int & parameter should remain an out-only parameter")));

		FIntProperty* ProcessReturn = CastField<FIntProperty>(ProcessWithOutParam->GetReturnProperty());
		ASSERT_THAT(IsNotNull(ProcessReturn, TEXT("ProcessWithOutParam should reflect int return")));
		ASSERT_THAT(IsTrue(ProcessReturn != nullptr && ProcessReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("ProcessWithOutParam return should carry CPF_ReturnParm")));

		const TArray<FProperty*> SplitParams = GetOrderedParameters(SplitWithRefs);
		ASSERT_THAT(AreEqual(3, SplitParams.Num(), TEXT("SplitWithRefs should expose three parameters in declaration order")));
		ASSERT_THAT(IsTrue(SplitParams.IsValidIndex(1) && SplitParams[1]->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("Left out parameter should carry CPF_OutParm")));
		ASSERT_THAT(IsTrue(SplitParams.IsValidIndex(2) && SplitParams[2]->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("Right out parameter should carry CPF_OutParm")));

		const TArray<FProperty*> StringParams = GetOrderedParameters(TransformString);
		ASSERT_THAT(AreEqual(2, StringParams.Num(), TEXT("TransformString should expose two parameters in declaration order")));
		ASSERT_THAT(IsTrue(StringParams.IsValidIndex(0) && StringParams[0]->HasAllPropertyFlags(CPF_ConstParm | CPF_OutParm | CPF_ReferenceParm),
			TEXT("const FString& parameter should carry const/out/reference flags")));
		ASSERT_THAT(IsTrue(StringParams.IsValidIndex(1) && StringParams[1]->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("FString & parameter should carry CPF_OutParm")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("parameter/ref UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedParameterCall ProcessInvoker(*TestRunner, Actor, TEXT("ProcessWithOutParam"));
		ASSERT_THAT(IsTrue(ProcessInvoker.IsValid(), TEXT("ProcessWithOutParam should be invokable")));
		if (!ProcessInvoker.IsValid())
		{
			return;
		}
		ProcessInvoker.AddParam<int32>(7);
		ProcessInvoker.AddParam<int32>(5);
		FProperty* AdjustedSlotProperty = nullptr;
		void* AdjustedSlot = nullptr;
		ASSERT_THAT(IsTrue(ProcessInvoker.AddParamSlot(AdjustedSlotProperty, AdjustedSlot),
			TEXT("ProcessWithOutParam should expose adjusted out slot")));
		FIntProperty* AdjustedIntProperty = CastField<FIntProperty>(AdjustedSlotProperty);
		ASSERT_THAT(IsNotNull(AdjustedIntProperty, TEXT("Adjusted out slot should be FIntProperty")));
		if (AdjustedSlot == nullptr || AdjustedIntProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(37, ProcessInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("ProcessWithOutParam should return value based on out calculation")));
		ASSERT_THAT(AreEqual(35, AdjustedIntProperty->GetPropertyValue(AdjustedSlot),
			TEXT("ProcessWithOutParam should write adjusted out value")));

		FReflectedParameterCall SplitInvoker(*TestRunner, Actor, TEXT("SplitWithRefs"));
		ASSERT_THAT(IsTrue(SplitInvoker.IsValid(), TEXT("SplitWithRefs should be invokable")));
		if (!SplitInvoker.IsValid())
		{
			return;
		}
		SplitInvoker.AddParam<int32>(41);
		FProperty* LeftSlotProperty = nullptr;
		void* LeftSlot = nullptr;
		FProperty* RightSlotProperty = nullptr;
		void* RightSlot = nullptr;
		ASSERT_THAT(IsTrue(SplitInvoker.AddParamSlot(LeftSlotProperty, LeftSlot), TEXT("SplitWithRefs should expose Left out slot")));
		ASSERT_THAT(IsTrue(SplitInvoker.AddParamSlot(RightSlotProperty, RightSlot), TEXT("SplitWithRefs should expose Right out slot")));
		FIntProperty* LeftIntProperty = CastField<FIntProperty>(LeftSlotProperty);
		FIntProperty* RightIntProperty = CastField<FIntProperty>(RightSlotProperty);
		ASSERT_THAT(IsNotNull(LeftIntProperty, TEXT("Left out slot should be FIntProperty")));
		ASSERT_THAT(IsNotNull(RightIntProperty, TEXT("Right out slot should be FIntProperty")));
		if (LeftSlot == nullptr || RightSlot == nullptr || LeftIntProperty == nullptr || RightIntProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(SplitInvoker.Call(), TEXT("SplitWithRefs should write both ref outputs")));
		ASSERT_THAT(AreEqual(20, LeftIntProperty->GetPropertyValue(LeftSlot), TEXT("SplitWithRefs should write Left")));
		ASSERT_THAT(AreEqual(21, RightIntProperty->GetPropertyValue(RightSlot), TEXT("SplitWithRefs should write Right")));

		FReflectedParameterCall StringInvoker(*TestRunner, Actor, TEXT("TransformString"));
		ASSERT_THAT(IsTrue(StringInvoker.IsValid(), TEXT("TransformString should be invokable")));
		if (!StringInvoker.IsValid())
		{
			return;
		}
		StringInvoker.AddParam<FString>(FString(TEXT("Input")));
		FProperty* OutputSlotProperty = nullptr;
		void* OutputSlot = nullptr;
		ASSERT_THAT(IsTrue(StringInvoker.AddParamSlot(OutputSlotProperty, OutputSlot),
			TEXT("TransformString should expose FString out slot")));
		FStrProperty* OutputStringProperty = CastField<FStrProperty>(OutputSlotProperty);
		ASSERT_THAT(IsNotNull(OutputStringProperty, TEXT("TransformString out slot should be FStrProperty")));
		if (OutputSlot == nullptr || OutputStringProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(StringInvoker.Call(), TEXT("TransformString should execute through ref output")));
		ASSERT_THAT(AreEqual(FString(TEXT("Input:processed")), OutputStringProperty->GetPropertyValue(OutputSlot),
			TEXT("TransformString should write FString out parameter")));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastOutput"), FString(TEXT("Input:processed")),
			TEXT("TransformString should update reflected state"))));

        const FString UParamRefSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionUParamRefActor : AActor
			{
				UFUNCTION(BlueprintCallable)
				void MutateWithUParamRef(UPARAM(ref) int& Value)
				{
					Value += 1;
				}
			}
			)AS");
        FUFunctionParameterFixture UParamRefFixture;
        const bool bUParamRefCompiled=UParamRefFixture.Start(UParamRefSource,TEXT("ASCoverageUFunctionUParamRefSyntax.as"),TEXT("ACoverageUFunctionUParamRefActor"));
        if(!bUParamRefCompiled)TestRunner->AddError(UParamRefFixture.Error);
        UClass* UParamRefClass=bUParamRefCompiled?UParamRefFixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionUParamRefActor")):nullptr;
        ASSERT_THAT(IsNotNull(UParamRefClass, TEXT("UPARAM(ref) parameter syntax should compile on UFUNCTION")));
        if (UParamRefClass != nullptr)
        {
            UFunction* MutateWithUParamRef = FindFunctionForTest(UParamRefClass, TEXT("MutateWithUParamRef"));
            ASSERT_THAT(IsNotNull(MutateWithUParamRef, TEXT("MutateWithUParamRef UFUNCTION should be generated")));
            if (MutateWithUParamRef != nullptr)
            {
                FProperty* RefValueParam = FindFProperty<FProperty>(MutateWithUParamRef, TEXT("Value"));
                ASSERT_THAT(IsTrue(RefValueParam != nullptr && RefValueParam->HasAllPropertyFlags(CPF_OutParm | CPF_ReferenceParm),
                    TEXT("UPARAM(ref) int& parameter should carry CPF_OutParm | CPF_ReferenceParm")));
            }
        }
	}
};
}
#endif
