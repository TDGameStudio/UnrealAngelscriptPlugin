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
namespace AngelscriptUFunctionOverrideDispatchTests
{
    struct FUFunctionOverrideDispatchFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-override-dispatch")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction override dispatch script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionOverrideDispatch_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction override dispatch Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASUFunctionOverrideDispatch_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction override dispatch World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction override dispatch GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionOverrideDispatchFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    // Own initialized UE parameter storage for both value inputs and output slots.
    struct FReflectedOverrideDispatchCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedOverrideDispatchCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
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
TEST_CLASS_WITH_FLAGS(UFunctionOverrideDispatch,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::BlueprintOverrideInheritanceMetadataMatrix.
    TEST_METHOD(BlueprintOverrideInheritanceMetadataMatrix)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionMetadataBase : AActor
			{
				UPROPERTY()
				int BaseCallCount = 0;

				UPROPERTY()
				int ChildCallCount = 0;

				UPROPERTY()
				FString LastLabel;

				UFUNCTION(BlueprintEvent, BlueprintCallable, Category="Coverage|Override", meta=(DisplayName="Decorated Compute", Keywords="coverage override metadata", AdvancedDisplay="Label", ToolTip="Parent metadata copied to override"))
				int DecoratedCompute(int Value, FString Label)
				{
					BaseCallCount += 1;
					LastLabel = Label;
					return Value + 1;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Override")
				int DispatchDecoratedCompute(int Value, FString Label)
				{
					return DecoratedCompute(Value, Label);
				}
			}

			UCLASS()
			class ACoverageUFunctionMetadataChild : ACoverageUFunctionMetadataBase
			{
				UFUNCTION(BlueprintOverride)
				int DecoratedCompute(int Value, FString Label)
				{
					ChildCallCount += 1;
					LastLabel = Label + ":child";
					return Value + 10;
				}
			}
			)AS");
        FUFunctionOverrideDispatchFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionBlueprintOverrideMetadata.as"),TEXT("ACoverageUFunctionMetadataChild"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* BaseClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionMetadataBase")):nullptr;
		ASSERT_THAT(IsNotNull(BaseClass, TEXT("BlueprintOverride metadata base actor should compile")));
		if (BaseClass == nullptr)
		{
			return;
		}

		UClass* ChildClass = Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionMetadataChild"));
		ASSERT_THAT(IsNotNull(ChildClass, TEXT("BlueprintOverride metadata child actor should be generated")));
		if (ChildClass == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ChildClass->IsChildOf(BaseClass),
			TEXT("BlueprintOverride metadata child should inherit from the AS base class")));

		UFunction* BaseDecoratedCompute = FindFunctionForTest(BaseClass, TEXT("DecoratedCompute"));
		UFunction* ChildDecoratedCompute = FindFunctionForTest(ChildClass, TEXT("DecoratedCompute"));
		UFunction* DispatchDecoratedCompute = FindFunctionForTest(ChildClass, TEXT("DispatchDecoratedCompute"));
		ASSERT_THAT(IsNotNull(BaseDecoratedCompute, TEXT("base BlueprintEvent function should be generated")));
		ASSERT_THAT(IsNotNull(ChildDecoratedCompute, TEXT("child BlueprintOverride function should be generated")));
		ASSERT_THAT(IsNotNull(DispatchDecoratedCompute, TEXT("inherited dispatch helper should be visible on child class")));
		if (BaseDecoratedCompute == nullptr || ChildDecoratedCompute == nullptr || DispatchDecoratedCompute == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(static_cast<UStruct*>(BaseDecoratedCompute), ChildDecoratedCompute->GetSuperStruct(),
			TEXT("child BlueprintOverride UFUNCTION should chain to the parent UFUNCTION")));
		ASSERT_THAT(IsTrue(HasAllFunctionFlags(BaseDecoratedCompute, FUNC_BlueprintEvent | FUNC_BlueprintCallable),
			TEXT("base BlueprintEvent should keep event and callable flags")));
		ASSERT_THAT(IsTrue(HasAllFunctionFlags(ChildDecoratedCompute, FUNC_BlueprintEvent | FUNC_BlueprintCallable),
			TEXT("child BlueprintOverride should inherit event and callable flags")));
		ASSERT_THAT(IsFalse(ChildDecoratedCompute->HasAnyFunctionFlags(FUNC_BlueprintPure),
			TEXT("non-pure parent event should not make child override pure")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|Override")), ChildDecoratedCompute->GetMetaData(TEXT("Category")),
			TEXT("child BlueprintOverride should copy Category metadata from parent")));
		ASSERT_THAT(AreEqual(FString(TEXT("Decorated Compute")), ChildDecoratedCompute->GetMetaData(TEXT("DisplayName")),
			TEXT("child BlueprintOverride should copy DisplayName metadata from parent")));
		ASSERT_THAT(AreEqual(FString(TEXT("coverage override metadata")), ChildDecoratedCompute->GetMetaData(TEXT("Keywords")),
			TEXT("child BlueprintOverride should copy Keywords metadata from parent")));
		ASSERT_THAT(AreEqual(FString(TEXT("Label")), ChildDecoratedCompute->GetMetaData(TEXT("AdvancedDisplay")),
			TEXT("child BlueprintOverride should copy AdvancedDisplay metadata from parent")));
		ASSERT_THAT(AreEqual(FString(TEXT("Parent metadata copied to override")), ChildDecoratedCompute->GetMetaData(TEXT("ToolTip")),
			TEXT("child BlueprintOverride should copy tooltip metadata from parent")));

		FIntProperty* ChildValueParam = CastField<FIntProperty>(FindParameterForTest(ChildDecoratedCompute, TEXT("Value")));
		FStrProperty* ChildLabelParam = CastField<FStrProperty>(FindParameterForTest(ChildDecoratedCompute, TEXT("Label")));
		FIntProperty* ChildReturn = CastField<FIntProperty>(ChildDecoratedCompute->GetReturnProperty());
		ASSERT_THAT(IsNotNull(ChildValueParam, TEXT("child BlueprintOverride should expose int input parameter")));
		ASSERT_THAT(IsNotNull(ChildLabelParam, TEXT("child BlueprintOverride should expose FString input parameter")));
		ASSERT_THAT(IsNotNull(ChildReturn, TEXT("child BlueprintOverride should expose int return parameter")));
		if (ChildValueParam == nullptr || ChildLabelParam == nullptr || ChildReturn == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsFalse(ChildValueParam->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("Value should remain a required parameter on the child override")));
		ASSERT_THAT(IsTrue(ChildLabelParam->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("AdvancedDisplay metadata should mark the copied Label parameter on the child override")));
		ASSERT_THAT(IsTrue(ChildReturn->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("child BlueprintOverride return should carry CPF_ReturnParm")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("BlueprintOverride metadata child actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedOverrideDispatchCall DirectOverrideInvoker(*TestRunner, Actor, TEXT("DecoratedCompute"));
		ASSERT_THAT(IsTrue(DirectOverrideInvoker.IsValid(), TEXT("child BlueprintOverride should be directly invokable")));
		if (!DirectOverrideInvoker.IsValid())
		{
			return;
		}
		DirectOverrideInvoker.AddParam<int32>(20);
		DirectOverrideInvoker.AddParam<FString>(FString(TEXT("direct")));
		ASSERT_THAT(AreEqual(30, DirectOverrideInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("direct child BlueprintOverride invocation should execute child implementation")));

		FReflectedOverrideDispatchCall DispatchInvoker(*TestRunner, Actor, TEXT("DispatchDecoratedCompute"));
		ASSERT_THAT(IsTrue(DispatchInvoker.IsValid(), TEXT("inherited dispatch helper should be invokable on child actor")));
		if (!DispatchInvoker.IsValid())
		{
			return;
		}
		DispatchInvoker.AddParam<int32>(32);
		DispatchInvoker.AddParam<FString>(FString(TEXT("dispatch")));
		ASSERT_THAT(AreEqual(42, DispatchInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("base dispatch helper should route virtual call to child BlueprintOverride implementation")));

		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("BaseCallCount"), 0,
			TEXT("child override calls should not execute the parent event body without Super"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ChildCallCount"), 2,
			TEXT("child override implementation should execute for direct and dispatch calls"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FStrProperty, FString>(*TestRunner, Actor, TEXT("LastLabel"), FString(TEXT("dispatch:child")),
			TEXT("child override should receive and store the dispatch label"))));
	}
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::BlueprintOverrideOutParameterAndSuperMatrix.
    TEST_METHOD(BlueprintOverrideOutParameterAndSuperMatrix)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionOutOverrideBase : AActor
			{
				UPROPERTY()
				int BaseCallCount = 0;

				UPROPERTY()
				int ChildCallCount = 0;

				UPROPERTY()
				int LastOutValue = 0;

				UFUNCTION(BlueprintEvent, BlueprintCallable, Category="Coverage|OutOverride", meta=(AdvancedDisplay="Label", DisplayName="Compute Out Value"))
				int ComputeOutValue(int Input, FString Label, int&out OutValue)
				{
					BaseCallCount += 1;
					OutValue = Input + Label.Len();
					LastOutValue = OutValue;
					return OutValue + 1;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|OutOverride")
				int DispatchOutValue(int Input, FString Label, int&out OutValue)
				{
					return ComputeOutValue(Input, Label, OutValue);
				}
			}

			UCLASS()
			class ACoverageUFunctionOutOverrideChild : ACoverageUFunctionOutOverrideBase
			{
				UFUNCTION(BlueprintOverride)
				int ComputeOutValue(int Input, FString Label, int&out OutValue)
				{
					ChildCallCount += 1;

					int ParentOut = 0;
					int ParentReturn = Super::ComputeOutValue(Input, Label, ParentOut);
					OutValue = ParentOut + 4;
					LastOutValue = OutValue;
					return ParentReturn + OutValue;
				}
			}
			)AS");
        FUFunctionOverrideDispatchFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionBlueprintOverrideOutSuper.as"),TEXT("ACoverageUFunctionOutOverrideChild"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* BaseClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionOutOverrideBase")):nullptr;
		ASSERT_THAT(IsNotNull(BaseClass, TEXT("BlueprintOverride out-param base actor should compile")));
		if (BaseClass == nullptr)
		{
			return;
		}

		UClass* ChildClass = Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionOutOverrideChild"));
		ASSERT_THAT(IsNotNull(ChildClass, TEXT("BlueprintOverride out-param child actor should be generated")));
		if (ChildClass == nullptr)
		{
			return;
		}

		UFunction* BaseComputeOutValue = FindFunctionForTest(BaseClass, TEXT("ComputeOutValue"));
		UFunction* ChildComputeOutValue = FindFunctionForTest(ChildClass, TEXT("ComputeOutValue"));
		UFunction* DispatchOutValue = FindFunctionForTest(ChildClass, TEXT("DispatchOutValue"));
		ASSERT_THAT(IsNotNull(BaseComputeOutValue, TEXT("base out-param BlueprintEvent should be generated")));
		ASSERT_THAT(IsNotNull(ChildComputeOutValue, TEXT("child out-param BlueprintOverride should be generated")));
		ASSERT_THAT(IsNotNull(DispatchOutValue, TEXT("out-param dispatch helper should be visible on child class")));
		if (BaseComputeOutValue == nullptr || ChildComputeOutValue == nullptr || DispatchOutValue == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(static_cast<UStruct*>(BaseComputeOutValue), ChildComputeOutValue->GetSuperStruct(),
			TEXT("child out-param override should chain to the parent UFUNCTION")));
		ASSERT_THAT(IsTrue(HasAllFunctionFlags(ChildComputeOutValue, FUNC_BlueprintEvent | FUNC_BlueprintCallable | FUNC_HasOutParms),
			TEXT("child out-param override should inherit event/callable/out flags")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|OutOverride")), ChildComputeOutValue->GetMetaData(TEXT("Category")),
			TEXT("child out-param override should copy Category metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Compute Out Value")), ChildComputeOutValue->GetMetaData(TEXT("DisplayName")),
			TEXT("child out-param override should copy DisplayName metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Label")), ChildComputeOutValue->GetMetaData(TEXT("AdvancedDisplay")),
			TEXT("child out-param override should copy AdvancedDisplay metadata")));

		FIntProperty* ChildInputParam = CastField<FIntProperty>(FindParameterForTest(ChildComputeOutValue, TEXT("Input")));
		FStrProperty* ChildLabelParam = CastField<FStrProperty>(FindParameterForTest(ChildComputeOutValue, TEXT("Label")));
		FIntProperty* ChildOutParam = CastField<FIntProperty>(FindParameterForTest(ChildComputeOutValue, TEXT("OutValue")));
		FIntProperty* ChildReturnParam = CastField<FIntProperty>(ChildComputeOutValue->GetReturnProperty());
		ASSERT_THAT(IsNotNull(ChildInputParam, TEXT("child out-param override should expose Input parameter")));
		ASSERT_THAT(IsNotNull(ChildLabelParam, TEXT("child out-param override should expose Label parameter")));
		ASSERT_THAT(IsNotNull(ChildOutParam, TEXT("child out-param override should expose OutValue parameter")));
		ASSERT_THAT(IsNotNull(ChildReturnParam, TEXT("child out-param override should expose return parameter")));
		if (ChildInputParam == nullptr || ChildLabelParam == nullptr || ChildOutParam == nullptr || ChildReturnParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsFalse(ChildInputParam->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("Input should remain a required parameter on copied out-param override metadata")));
		ASSERT_THAT(IsTrue(ChildLabelParam->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("copied AdvancedDisplay metadata should mark Label")));
		ASSERT_THAT(IsTrue(ChildOutParam->HasAnyPropertyFlags(CPF_OutParm),
			TEXT("child out-param override should carry CPF_OutParm")));
		ASSERT_THAT(IsFalse(ChildOutParam->HasAnyPropertyFlags(CPF_ReferenceParm),
			TEXT("child out-param override should keep OutValue as out-only")));
		ASSERT_THAT(IsTrue(ChildReturnParam->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("child out-param override return should carry CPF_ReturnParm")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("BlueprintOverride out-param child actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedOverrideDispatchCall DirectInvoker(*TestRunner, Actor, TEXT("ComputeOutValue"));
		ASSERT_THAT(IsTrue(DirectInvoker.IsValid(), TEXT("child out-param override should be directly invokable")));
		if (!DirectInvoker.IsValid())
		{
			return;
		}
		DirectInvoker.AddParam<int32>(20);
		DirectInvoker.AddParam<FString>(FString(TEXT("abc")));
		FProperty* DirectOutSlotProperty = nullptr;
		void* DirectOutSlot = nullptr;
		ASSERT_THAT(IsTrue(DirectInvoker.AddParamSlot(DirectOutSlotProperty, DirectOutSlot),
			TEXT("child direct out-param override should expose out slot")));
		FIntProperty* DirectOutSlotInt = CastField<FIntProperty>(DirectOutSlotProperty);
		ASSERT_THAT(IsNotNull(DirectOutSlotInt, TEXT("child direct out-param slot should be FIntProperty")));
		if (DirectOutSlot == nullptr || DirectOutSlotInt == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(51, DirectInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("child direct out-param override should combine Super return and child out value")));
		ASSERT_THAT(AreEqual(27, DirectOutSlotInt->GetPropertyValue(DirectOutSlot),
			TEXT("child direct out-param override should write mutated out value")));

		FReflectedOverrideDispatchCall DispatchInvoker(*TestRunner, Actor, TEXT("DispatchOutValue"));
		ASSERT_THAT(IsTrue(DispatchInvoker.IsValid(), TEXT("out-param dispatch helper should be invokable")));
		if (!DispatchInvoker.IsValid())
		{
			return;
		}
		DispatchInvoker.AddParam<int32>(15);
		DispatchInvoker.AddParam<FString>(FString(TEXT("abcd")));
		FProperty* DispatchOutSlotProperty = nullptr;
		void* DispatchOutSlot = nullptr;
		ASSERT_THAT(IsTrue(DispatchInvoker.AddParamSlot(DispatchOutSlotProperty, DispatchOutSlot),
			TEXT("dispatch helper should expose out slot")));
		FIntProperty* DispatchOutSlotInt = CastField<FIntProperty>(DispatchOutSlotProperty);
		ASSERT_THAT(IsNotNull(DispatchOutSlotInt, TEXT("dispatch out slot should be FIntProperty")));
		if (DispatchOutSlot == nullptr || DispatchOutSlotInt == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(43, DispatchInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("dispatch helper should route virtual out-param call to child override")));
		ASSERT_THAT(AreEqual(23, DispatchOutSlotInt->GetPropertyValue(DispatchOutSlot),
			TEXT("dispatch helper should receive child-written out value")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("BaseCallCount"), 2,
			TEXT("Super::ComputeOutValue should execute parent body for direct and dispatch calls"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("ChildCallCount"), 2,
			TEXT("child out-param override should execute for direct and dispatch calls"))));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("LastOutValue"), 23,
			TEXT("child out-param override should store the last child-written out value"))));
	}
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::ConstBlueprintPureOverrideMatrix.
    TEST_METHOD(ConstBlueprintPureOverrideMatrix)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionPureOverrideBase : AActor
			{
				UPROPERTY()
				int StoredValue = 7;

				UFUNCTION(BlueprintPure, BlueprintEvent, Category="Coverage|PureOverride", meta=(DisplayName="Compute Pure Value", CompactNodeTitle="PURE", AdvancedDisplay="Bias"))
				int ComputePureValue(int Scale, int Bias = 1) const
				{
					return StoredValue * Scale + Bias;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|PureOverride")
				int DispatchPureValue(int Scale, int Bias = 1) const
				{
					return ComputePureValue(Scale, Bias);
				}
			}

			UCLASS()
			class ACoverageUFunctionPureOverrideChild : ACoverageUFunctionPureOverrideBase
			{
				UFUNCTION(BlueprintOverride)
				int ComputePureValue(int Scale, int Bias = 1) const
				{
					return StoredValue * Scale + Bias + 10;
				}
			}
			)AS");
        FUFunctionOverrideDispatchFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionConstPureOverride.as"),TEXT("ACoverageUFunctionPureOverrideChild"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* BaseClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionPureOverrideBase")):nullptr;
		ASSERT_THAT(IsNotNull(BaseClass, TEXT("const pure override base actor should compile")));
		if (BaseClass == nullptr)
		{
			return;
		}

		UClass* ChildClass = Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionPureOverrideChild"));
		ASSERT_THAT(IsNotNull(ChildClass, TEXT("const pure override child actor should be generated")));
		if (ChildClass == nullptr)
		{
			return;
		}

		UFunction* BaseComputePureValue = FindFunctionForTest(BaseClass, TEXT("ComputePureValue"));
		UFunction* ChildComputePureValue = FindFunctionForTest(ChildClass, TEXT("ComputePureValue"));
		UFunction* DispatchPureValue = FindFunctionForTest(ChildClass, TEXT("DispatchPureValue"));
		ASSERT_THAT(IsNotNull(BaseComputePureValue, TEXT("base BlueprintPure BlueprintEvent should be generated")));
		ASSERT_THAT(IsNotNull(ChildComputePureValue, TEXT("child BlueprintOverride of pure event should be generated")));
		ASSERT_THAT(IsNotNull(DispatchPureValue, TEXT("inherited pure dispatch helper should be visible on child class")));
		if (BaseComputePureValue == nullptr || ChildComputePureValue == nullptr || DispatchPureValue == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(BaseComputePureValue, FUNC_BlueprintPure | FUNC_BlueprintEvent | FUNC_Const),
			TEXT("base pure event should carry pure, event, and const flags")));
		ASSERT_THAT(IsFalse(BaseComputePureValue->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("BlueprintPure BlueprintEvent without explicit BlueprintCallable should stay non-callable in the current fork")));
		ASSERT_THAT(IsTrue(HasAllFunctionFlags(ChildComputePureValue, FUNC_BlueprintPure | FUNC_BlueprintEvent | FUNC_Const),
			TEXT("child override should inherit pure, event, and const flags")));
		ASSERT_THAT(IsFalse(ChildComputePureValue->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("child pure override should preserve the parent event's non-callable boundary")));
		ASSERT_THAT(AreEqual(static_cast<UStruct*>(BaseComputePureValue), ChildComputePureValue->GetSuperStruct(),
			TEXT("child pure override should chain to the parent UFunction")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|PureOverride")), ChildComputePureValue->GetMetaData(TEXT("Category")),
			TEXT("child pure override should copy Category metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Compute Pure Value")), ChildComputePureValue->GetMetaData(TEXT("DisplayName")),
			TEXT("child pure override should copy DisplayName metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("PURE")), ChildComputePureValue->GetMetaData(TEXT("CompactNodeTitle")),
			TEXT("child pure override should copy CompactNodeTitle metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Bias")), ChildComputePureValue->GetMetaData(TEXT("AdvancedDisplay")),
			TEXT("child pure override should copy AdvancedDisplay metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("1")), ChildComputePureValue->GetMetaData(TEXT("CPP_Default_Bias")),
			TEXT("child pure override should preserve copied default parameter metadata")));

		FIntProperty* ChildScaleParam = CastField<FIntProperty>(FindParameterForTest(ChildComputePureValue, TEXT("Scale")));
		FIntProperty* ChildBiasParam = CastField<FIntProperty>(FindParameterForTest(ChildComputePureValue, TEXT("Bias")));
		FIntProperty* ChildReturnParam = CastField<FIntProperty>(ChildComputePureValue->GetReturnProperty());
		ASSERT_THAT(IsNotNull(ChildScaleParam, TEXT("child pure override should expose Scale parameter")));
		ASSERT_THAT(IsNotNull(ChildBiasParam, TEXT("child pure override should expose Bias parameter")));
		ASSERT_THAT(IsNotNull(ChildReturnParam, TEXT("child pure override should expose return parameter")));
		if (ChildScaleParam == nullptr || ChildBiasParam == nullptr || ChildReturnParam == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsFalse(ChildScaleParam->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("Scale should remain a required parameter")));
		ASSERT_THAT(IsTrue(ChildBiasParam->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("copied AdvancedDisplay should mark Bias on the child override")));
		ASSERT_THAT(IsTrue(ChildReturnParam->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("child pure override return should carry CPF_ReturnParm")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("const pure override child actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedOverrideDispatchCall DirectInvoker(*TestRunner, Actor, TEXT("ComputePureValue"));
		ASSERT_THAT(IsTrue(DirectInvoker.IsValid(), TEXT("child pure override should be directly invokable")));
		if (!DirectInvoker.IsValid())
		{
			return;
		}
		DirectInvoker.AddParam<int32>(4);
		DirectInvoker.AddParam<int32>(4);
		ASSERT_THAT(AreEqual(42, DirectInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("direct pure override invocation should execute child body")));

		FReflectedOverrideDispatchCall DispatchInvoker(*TestRunner, Actor, TEXT("DispatchPureValue"));
		ASSERT_THAT(IsTrue(DispatchInvoker.IsValid(), TEXT("inherited pure dispatch helper should be invokable")));
		if (!DispatchInvoker.IsValid())
		{
			return;
		}
		DispatchInvoker.AddParam<int32>(5);
		DispatchInvoker.AddParam<int32>(-3);
		ASSERT_THAT(AreEqual(42, DispatchInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("base const dispatch helper should route to the child pure override")));
	}
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::RecursionAndVirtualOverrideDispatch.
    TEST_METHOD(RecursionAndVirtualOverrideDispatch)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionVirtualBase : AActor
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
			}

			UCLASS()
			class ACoverageUFunctionVirtualChild : ACoverageUFunctionVirtualBase
			{
				UFUNCTION(BlueprintOverride)
				int ComputeVirtual(int Value)
				{
					TraceValue = TraceValue * 10 + 2;
					return Value + 10;
				}
			}
			)AS");
        FUFunctionOverrideDispatchFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionRecursionVirtualSuper.as"),TEXT("ACoverageUFunctionVirtualBase"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* BaseClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionVirtualBase")):nullptr;
		ASSERT_THAT(IsNotNull(BaseClass, TEXT("Virtual UFUNCTION base class should compile")));
		if (BaseClass == nullptr)
		{
			return;
		}

		UClass* ChildClass = Fixture.Runtime.FindScriptClass(TEXT("ACoverageUFunctionVirtualChild"));
		ASSERT_THAT(IsNotNull(ChildClass, TEXT("Virtual UFUNCTION child class should be generated")));
		if (ChildClass == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ChildClass->IsChildOf(BaseClass), TEXT("Virtual child class should inherit from base class")));

		UFunction* BaseComputeVirtual = FindFunctionForTest(BaseClass, TEXT("ComputeVirtual"));
		UFunction* ChildComputeVirtual = FindFunctionForTest(ChildClass, TEXT("ComputeVirtual"));
		UFunction* FactorialFunction = FindFunctionForTest(BaseClass, TEXT("Factorial"));
		ASSERT_THAT(IsNotNull(BaseComputeVirtual, TEXT("Base BlueprintEvent virtual method should be generated")));
		ASSERT_THAT(IsNotNull(ChildComputeVirtual, TEXT("Child BlueprintOverride virtual method should be generated")));
		ASSERT_THAT(IsNotNull(FactorialFunction, TEXT("Recursive UFUNCTION should be generated")));
		if (BaseComputeVirtual == nullptr || ChildComputeVirtual == nullptr || FactorialFunction == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(BaseComputeVirtual->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("Base virtual method should be a BlueprintEvent")));
		ASSERT_THAT(IsTrue(ChildComputeVirtual->HasAnyFunctionFlags(FUNC_BlueprintEvent),
			TEXT("Child virtual override should surface as a BlueprintEvent")));

		AActor* BaseActor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(BaseActor, TEXT("Virtual base actor should spawn")));
		if (BaseActor == nullptr)
		{
			return;
		}

		AActor* ChildActor = Fixture.World->SpawnActor<AActor>(ChildClass,FTransform::Identity);
		ASSERT_THAT(IsNotNull(ChildActor, TEXT("Virtual child actor should spawn")));
		if (ChildActor == nullptr)
		{
			return;
		}

		FReflectedOverrideDispatchCall BaseDispatchInvoker(*TestRunner, BaseActor, TEXT("DispatchVirtual"));
		ASSERT_THAT(IsTrue(BaseDispatchInvoker.IsValid(), TEXT("Base virtual dispatch helper should be invokable through reflection")));
		if (!BaseDispatchInvoker.IsValid())
		{
			return;
		}
		BaseDispatchInvoker.AddParam<int32>(7);
		ASSERT_THAT(AreEqual(8, BaseDispatchInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Base call site should execute the parent BlueprintEvent implementation")));

		FReflectedOverrideDispatchCall FactorialInvoker(*TestRunner, ChildActor, TEXT("Factorial"));
		ASSERT_THAT(IsTrue(FactorialInvoker.IsValid(), TEXT("Recursive UFUNCTION should be invokable through reflection")));
		if (!FactorialInvoker.IsValid())
		{
			return;
		}
		FactorialInvoker.AddParam<int32>(5);
		ASSERT_THAT(AreEqual(120, FactorialInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Recursive UFUNCTION should call itself until the base case")));

		FReflectedOverrideDispatchCall DispatchInvoker(*TestRunner, ChildActor, TEXT("DispatchVirtual"));
		ASSERT_THAT(IsTrue(DispatchInvoker.IsValid(), TEXT("Virtual dispatch helper should be invokable through reflection")));
		if (!DispatchInvoker.IsValid())
		{
			return;
		}
		DispatchInvoker.AddParam<int32>(7);
		ASSERT_THAT(AreEqual(17, DispatchInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Inherited base call site should dispatch to child BlueprintOverride")));

		int32 BaseTraceValue = 0;
		int32 TraceValue = 0;
		ASSERT_THAT(IsTrue(ReadIntProperty(*TestRunner, BaseActor, TEXT("TraceValue"), BaseTraceValue),
			TEXT("Base TraceValue should be readable after virtual dispatch")));
		ASSERT_THAT(IsTrue(ReadIntProperty(*TestRunner, ChildActor, TEXT("TraceValue"), TraceValue),
			TEXT("TraceValue should be readable after virtual dispatch")));
		ASSERT_THAT(AreEqual(1, BaseTraceValue,
			TEXT("Base virtual dispatch should run the parent BlueprintEvent implementation")));
		ASSERT_THAT(AreEqual(2, TraceValue,
			TEXT("Inherited virtual dispatch should run only the child BlueprintOverride implementation")));
	}
};
}
#endif
