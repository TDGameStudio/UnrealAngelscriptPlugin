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

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptUFunctionMetadataTests
{
    struct FUFunctionMetadataFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-metadata")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction metadata script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionMetadata_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction metadata Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASUFunctionMetadata_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction metadata World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction metadata GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionMetadataFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    // Native-owned initialized parameter memory enters the same ProcessEvent route used by UE.
    struct FReflectedMetadataCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedMetadataCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
        {
            if(!Test.TestNotNull(TEXT("Reflected call requires a UObject"),Target)) return;
            Function=Target->FindFunction(Name);
            if(!Test.TestNotNull(*FString::Printf(TEXT("Missing reflected function %s"),*Name.ToString()),Function)) return;
            if(Function->ParmsSize>0)
            {
                Parameters=MakeUnique<FStructOnScope>(Function);
                if(!Test.TestNotNull(TEXT("Reflected call requires initialized parameter storage"),Parameters->GetStructMemory())) return;
            }
            for(TFieldIterator<FProperty> It(Function);It;++It)
                if(It->HasAnyPropertyFlags(CPF_Parm)&&!It->HasAnyPropertyFlags(CPF_ReturnParm)) Inputs.Add(*It);
            Inputs.Sort([](const FProperty& A,const FProperty& B){return A.GetOffset_ForUFunction()<B.GetOffset_ForUFunction();});
            Valid=true;
        }
        bool IsValid() const {return Valid;}
        void* GetParamsMemory() const {return Parameters?Parameters->GetStructMemory():nullptr;}
        template<typename ValueType> void AddParam(ValueType Value)
        {
            if(!Valid||!Test.TestTrue(TEXT("Reflected int input must exist"),Inputs.IsValidIndex(NextInput))) {Valid=false; return;}
            const auto* Property=CastField<FIntProperty>(Inputs[NextInput++]);
            if(!Test.TestNotNull(TEXT("Reflected int input must have an int property"),Property)) {Valid=false; return;}
            Property->SetPropertyValue_InContainer(GetParamsMemory(),static_cast<int32>(Value));
        }
        bool Call()
        {
            if(!Valid||!Test.TestEqual(TEXT("Every reflected input must have a value"),NextInput,Inputs.Num())) return false;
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

TEST_CLASS_WITH_FLAGS(UFunctionMetadata,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::UFunctionSpecifiersAndMetadata.
    TEST_METHOD(UFunctionSpecifiersAndMetadata)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionSpecifiersActor : AActor
			{
				UPROPERTY()
				int StoredValue = 0;

				UFUNCTION(BlueprintCallable, Category="Coverage|Functions", CallInEditor, meta=(DisplayName="Visible Action", Keywords="coverage keyword action", ToolTip="Function tooltip text", ShortToolTip="Short function tooltip", CompactNodeTitle="ACT"))
				void VisibleAction(int Value)
				{
					StoredValue = Value;
				}

				UFUNCTION(BlueprintPure, Category="Coverage|Functions", meta=(DisplayName="Read Stored Value"))
				int ReadStoredValue() const
				{
					return StoredValue;
				}

				UFUNCTION(Exec, Category="Coverage|Console")
				void CoverageExecCommand()
				{
					StoredValue = 77;
				}
			}
			)AS");
        FUFunctionMetadataFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionSpecifiersAndMetadata.as"),TEXT("ACoverageUFunctionSpecifiersActor"));
        if(!Started) TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Actor->GetClass():nullptr;

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UFUNCTION specifier actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* VisibleAction = FindFunctionForTest(ScriptClass, TEXT("VisibleAction"));
		ASSERT_THAT(IsNotNull(VisibleAction, TEXT("VisibleAction should be generated")));
		if (VisibleAction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(VisibleAction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("BlueprintCallable should set FUNC_BlueprintCallable")));
		ASSERT_THAT(IsFalse(VisibleAction->HasAnyFunctionFlags(FUNC_BlueprintPure),
			TEXT("BlueprintCallable action should not be pure")));
        TestRunner->AddInfo(FString::Printf(TEXT("Published VisibleAction Category='%s', CallInEditor='%s'"), *VisibleAction->GetMetaData(TEXT("Category")), *VisibleAction->GetMetaData(TEXT("CallInEditor"))));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|Functions")), VisibleAction->GetMetaData(TEXT("Category")),
			TEXT("UFUNCTION Category should be preserved")));
		ASSERT_THAT(IsTrue(VisibleAction->HasMetaData(TEXT("CallInEditor")),
			TEXT("CallInEditor should be preserved as function metadata")));
		ASSERT_THAT(AreEqual(FString(TEXT("Visible Action")), VisibleAction->GetMetaData(TEXT("DisplayName")),
			TEXT("meta DisplayName should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("coverage keyword action")), VisibleAction->GetMetaData(TEXT("Keywords")),
			TEXT("meta Keywords should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("Function tooltip text")), VisibleAction->GetMetaData(TEXT("ToolTip")),
			TEXT("meta ToolTip should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("Short function tooltip")), VisibleAction->GetMetaData(TEXT("ShortToolTip")),
			TEXT("meta ShortToolTip should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("ACT")), VisibleAction->GetMetaData(TEXT("CompactNodeTitle")),
			TEXT("meta CompactNodeTitle should be preserved")));

		UFunction* ReadStoredValue = FindFunctionForTest(ScriptClass, TEXT("ReadStoredValue"));
		ASSERT_THAT(IsNotNull(ReadStoredValue, TEXT("ReadStoredValue should be generated")));
		if (ReadStoredValue == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ReadStoredValue->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("BlueprintPure should also be BlueprintCallable for reflection")));
		ASSERT_THAT(IsTrue(ReadStoredValue->HasAnyFunctionFlags(FUNC_BlueprintPure),
			TEXT("BlueprintPure should set FUNC_BlueprintPure")));
		ASSERT_THAT(IsTrue(ReadStoredValue->HasAnyFunctionFlags(FUNC_Const),
			TEXT("const method should set FUNC_Const")));
		ASSERT_THAT(AreEqual(FString(TEXT("Read Stored Value")), ReadStoredValue->GetMetaData(TEXT("DisplayName")),
			TEXT("BlueprintPure DisplayName metadata should be preserved")));

		UFunction* CoverageExecCommand = FindFunctionForTest(ScriptClass, TEXT("CoverageExecCommand"));
		ASSERT_THAT(IsNotNull(CoverageExecCommand, TEXT("CoverageExecCommand should be generated")));
		if (CoverageExecCommand == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(CoverageExecCommand->HasAnyFunctionFlags(FUNC_Exec),
			TEXT("Exec should set FUNC_Exec")));
		ASSERT_THAT(AreEqual(FString(TEXT("Coverage|Console")), CoverageExecCommand->GetMetaData(TEXT("Category")),
			TEXT("Exec function Category should be preserved")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("UFUNCTION specifier actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		// The fixture has entered BeginPlay in a real initialized World.

		FReflectedMetadataCall VisibleActionInvoker(*TestRunner, Actor, TEXT("VisibleAction"));
		ASSERT_THAT(IsTrue(VisibleActionInvoker.IsValid(), TEXT("VisibleAction should be invokable through reflection")));
		if (!VisibleActionInvoker.IsValid())
		{
			return;
		}
		VisibleActionInvoker.AddParam<int32>(42);
		ASSERT_THAT(IsTrue(VisibleActionInvoker.Call(), TEXT("VisibleAction reflected invocation should succeed")));

		FReflectedMetadataCall ReadStoredValueInvoker(*TestRunner, Actor, TEXT("ReadStoredValue"));
		ASSERT_THAT(IsTrue(ReadStoredValueInvoker.IsValid(), TEXT("ReadStoredValue should be invokable through reflection")));
		if (!ReadStoredValueInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(42, ReadStoredValueInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("BlueprintCallable reflected invocation should update state visible to the pure getter")));

		FReflectedMetadataCall CoverageExecInvoker(*TestRunner, Actor, TEXT("CoverageExecCommand"));
		ASSERT_THAT(IsTrue(CoverageExecInvoker.IsValid(), TEXT("CoverageExecCommand should be invokable through reflection")));
		if (!CoverageExecInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(IsTrue(CoverageExecInvoker.Call(), TEXT("Exec reflected invocation should succeed")));
		ASSERT_THAT(AreEqual(77, ReadStoredValueInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("Exec reflected invocation should update script actor state")));
	}

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::UFunctionParameterMetadata.
    TEST_METHOD(UFunctionParameterMetadata)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionParameterActor : AActor
			{
				UFUNCTION(BlueprintCallable, Category="Coverage|Parameters", meta=(
					AdvancedDisplay="OptionalValue,OptionalLabel",
					DefaultToSelf="Target",
					HidePin="Target",
					AutoCreateRefTerm="OptionalLabel"))
				void ConfigureAdvanced(UObject Target, int RequiredValue, int OptionalValue, const FString&in OptionalLabel)
				{
				}
			}
			)AS");
        FUFunctionMetadataFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionParameterMetadata.as"),TEXT("ACoverageUFunctionParameterActor"));
        if(!Started) TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Actor->GetClass():nullptr;

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UFUNCTION parameter metadata actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* ConfigureAdvanced = FindFunctionForTest(ScriptClass, TEXT("ConfigureAdvanced"));
		ASSERT_THAT(IsNotNull(ConfigureAdvanced, TEXT("ConfigureAdvanced should be generated")));
		if (ConfigureAdvanced == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("OptionalValue,OptionalLabel")), ConfigureAdvanced->GetMetaData(TEXT("AdvancedDisplay")),
			TEXT("AdvancedDisplay metadata should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("Target")), ConfigureAdvanced->GetMetaData(TEXT("DefaultToSelf")),
			TEXT("DefaultToSelf metadata should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("Target")), ConfigureAdvanced->GetMetaData(TEXT("HidePin")),
			TEXT("HidePin metadata should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("OptionalLabel")), ConfigureAdvanced->GetMetaData(TEXT("AutoCreateRefTerm")),
			TEXT("AutoCreateRefTerm metadata should be preserved")));

		FProperty* TargetParam = FindParameterForTest(ConfigureAdvanced, TEXT("Target"));
		ASSERT_THAT(IsNotNull(TargetParam, TEXT("Target parameter should be reflected")));
		if (TargetParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsFalse(TargetParam->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("Target should not be marked AdvancedDisplay")));

		FProperty* RequiredValueParam = FindParameterForTest(ConfigureAdvanced, TEXT("RequiredValue"));
		ASSERT_THAT(IsNotNull(RequiredValueParam, TEXT("RequiredValue parameter should be reflected")));
		if (RequiredValueParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsFalse(RequiredValueParam->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("RequiredValue should not be marked AdvancedDisplay")));

		FProperty* OptionalValueParam = FindParameterForTest(ConfigureAdvanced, TEXT("OptionalValue"));
		ASSERT_THAT(IsNotNull(OptionalValueParam, TEXT("OptionalValue parameter should be reflected")));
		if (OptionalValueParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(OptionalValueParam->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("OptionalValue should be marked AdvancedDisplay")));

		FProperty* OptionalLabelParam = FindParameterForTest(ConfigureAdvanced, TEXT("OptionalLabel"));
		ASSERT_THAT(IsNotNull(OptionalLabelParam, TEXT("OptionalLabel parameter should be reflected")));
		if (OptionalLabelParam == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(OptionalLabelParam->HasAnyPropertyFlags(CPF_AdvancedDisplay),
			TEXT("OptionalLabel should be marked AdvancedDisplay")));
	}
};
}
#endif
