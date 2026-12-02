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
namespace AngelscriptUFunctionExposureTests
{
    struct FUFunctionExposureFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-exposure")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction exposure script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionExposure_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction exposure Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASUFunctionExposure_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction exposure World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction exposure GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionExposureFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    // Native-owned initialized parameter memory enters the same ProcessEvent route used by UE.
    struct FReflectedExposureCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedExposureCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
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
    bool HasAllFunctionFlags(const UFunction* Function,EFunctionFlags RequiredFlags){return Function&&Function->HasAllFunctionFlags(RequiredFlags);}

TEST_CLASS_WITH_FLAGS(UFunctionExposure,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::UFunctionSpecifierFlagEdges.
    TEST_METHOD(UFunctionSpecifierFlagEdges)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionFlagEdgeActor : AActor
			{
				UPROPERTY()
				int StoredValue = 0;

				UFUNCTION(NotBlueprintCallable)
				void HiddenAction(int Value)
				{
					StoredValue = Value;
				}

				UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, BlueprintProtected, meta=(DeprecatedFunction, DeprecationMessage="Use ReplacementAction"))
				void AuthorityProtectedAction(int Value)
				{
					StoredValue = Value + 10;
				}

				UFUNCTION(BlueprintCallable)
				int ReadStoredValue() const
				{
					return StoredValue;
				}
			}
			)AS");
        FUFunctionExposureFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionSpecifierFlagEdges.as"),TEXT("ACoverageUFunctionFlagEdgeActor"));
        if(!Started) TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Actor->GetClass():nullptr;

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UFUNCTION flag-edge actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* HiddenAction = FindFunctionForTest(ScriptClass, TEXT("HiddenAction"));
		UFunction* AuthorityProtectedAction = FindFunctionForTest(ScriptClass, TEXT("AuthorityProtectedAction"));
		UFunction* ReadStoredValue = FindFunctionForTest(ScriptClass, TEXT("ReadStoredValue"));
		ASSERT_THAT(IsNotNull(HiddenAction, TEXT("NotBlueprintCallable UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(AuthorityProtectedAction, TEXT("authority/protected UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReadStoredValue, TEXT("flag-edge getter should be generated")));
		if (HiddenAction == nullptr || AuthorityProtectedAction == nullptr || ReadStoredValue == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsFalse(HiddenAction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("NotBlueprintCallable should suppress default FUNC_BlueprintCallable")));
		ASSERT_THAT(IsFalse(HiddenAction->HasAnyFunctionFlags(FUNC_BlueprintPure | FUNC_BlueprintEvent),
			TEXT("NotBlueprintCallable should not accidentally add pure or event flags")));
		ASSERT_THAT(IsTrue(AuthorityProtectedAction->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("BlueprintCallable should still be present on authority/protected functions")));
		ASSERT_THAT(IsTrue(AuthorityProtectedAction->HasAnyFunctionFlags(FUNC_BlueprintAuthorityOnly),
			TEXT("BlueprintAuthorityOnly should set FUNC_BlueprintAuthorityOnly")));
		ASSERT_THAT(IsTrue(AuthorityProtectedAction->HasMetaData(TEXT("BlueprintProtected")),
			TEXT("BlueprintProtected should round-trip as UFunction metadata")));
		ASSERT_THAT(IsTrue(AuthorityProtectedAction->HasMetaData(TEXT("DeprecatedFunction")),
			TEXT("DeprecatedFunction metadata should be preserved")));
		ASSERT_THAT(AreEqual(FString(TEXT("Use ReplacementAction")), AuthorityProtectedAction->GetMetaData(TEXT("DeprecationMessage")),
			TEXT("DeprecationMessage metadata should be preserved")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("UFUNCTION flag-edge actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedExposureCall HiddenInvoker(*TestRunner, Actor, TEXT("HiddenAction"));
		ASSERT_THAT(IsTrue(HiddenInvoker.IsValid(), TEXT("NotBlueprintCallable generated UFUNCTION should remain reflectively invokable")));
		if (!HiddenInvoker.IsValid())
		{
			return;
		}
		HiddenInvoker.AddParam<int32>(31);
		ASSERT_THAT(IsTrue(HiddenInvoker.Call(), TEXT("NotBlueprintCallable generated UFUNCTION should execute")));

		FReflectedExposureCall GetterAfterHidden(*TestRunner, Actor, TEXT("ReadStoredValue"));
		ASSERT_THAT(IsTrue(GetterAfterHidden.IsValid(), TEXT("flag-edge getter should be invokable after hidden call")));
		if (!GetterAfterHidden.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(31, GetterAfterHidden.CallAndReturn<int32>(INDEX_NONE),
			TEXT("NotBlueprintCallable invocation should update actor state")));

		FReflectedExposureCall AuthorityInvoker(*TestRunner, Actor, TEXT("AuthorityProtectedAction"));
		ASSERT_THAT(IsTrue(AuthorityInvoker.IsValid(), TEXT("authority/protected UFUNCTION should be reflectively invokable")));
		if (!AuthorityInvoker.IsValid())
		{
			return;
		}
		AuthorityInvoker.AddParam<int32>(32);
		ASSERT_THAT(IsTrue(AuthorityInvoker.Call(), TEXT("authority/protected UFUNCTION should execute")));

		FReflectedExposureCall GetterAfterAuthority(*TestRunner, Actor, TEXT("ReadStoredValue"));
		ASSERT_THAT(IsTrue(GetterAfterAuthority.IsValid(), TEXT("flag-edge getter should be invokable after authority call")));
		if (!GetterAfterAuthority.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(42, GetterAfterAuthority.CallAndReturn<int32>(INDEX_NONE),
			TEXT("authority/protected invocation should update actor state")));
	}

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::EditorExecAndAuthoritySpecifierCombinations.
    TEST_METHOD(EditorExecAndAuthoritySpecifierCombinations)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionEditorExecActor : AActor
			{
				UPROPERTY()
				int StoredValue = 0;

				UFUNCTION(Exec, Category="Coverage|Console")
				void PlainExecCommand(int Value)
				{
					StoredValue = Value + 1;
				}

				UFUNCTION(BlueprintCallable, Exec, CallInEditor, Category="Coverage|Console")
				void CallableEditorExecCommand(int Value)
				{
					StoredValue = Value + 2;
				}

				UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, CallInEditor, Category="Coverage|Authority")
				void AuthorityEditorAction(int Value)
				{
					StoredValue = Value + 3;
				}

				UFUNCTION(NotBlueprintCallable, Exec, CallInEditor, Category="Coverage|Console")
				void HiddenEditorExecCommand(int Value)
				{
					StoredValue = Value + 4;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Console")
				int ReadStoredValue() const
				{
					return StoredValue;
				}
			}
			)AS");
        FUFunctionExposureFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionEditorExecAuthority.as"),TEXT("ACoverageUFunctionEditorExecActor"));
        if(!Started) TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Actor->GetClass():nullptr;

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("editor/exec/authority UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* PlainExecCommand = FindFunctionForTest(ScriptClass, TEXT("PlainExecCommand"));
		UFunction* CallableEditorExecCommand = FindFunctionForTest(ScriptClass, TEXT("CallableEditorExecCommand"));
		UFunction* AuthorityEditorAction = FindFunctionForTest(ScriptClass, TEXT("AuthorityEditorAction"));
		UFunction* HiddenEditorExecCommand = FindFunctionForTest(ScriptClass, TEXT("HiddenEditorExecCommand"));
		UFunction* ReadStoredValue = FindFunctionForTest(ScriptClass, TEXT("ReadStoredValue"));
		ASSERT_THAT(IsNotNull(PlainExecCommand, TEXT("plain Exec UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(CallableEditorExecCommand, TEXT("BlueprintCallable Exec CallInEditor UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(AuthorityEditorAction, TEXT("authority CallInEditor UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(HiddenEditorExecCommand, TEXT("hidden Exec CallInEditor UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ReadStoredValue, TEXT("editor/exec readback UFUNCTION should be generated")));
		if (PlainExecCommand == nullptr || CallableEditorExecCommand == nullptr || AuthorityEditorAction == nullptr
			|| HiddenEditorExecCommand == nullptr || ReadStoredValue == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(PlainExecCommand->HasAnyFunctionFlags(FUNC_Exec),
			TEXT("Exec should set FUNC_Exec on a non-callable UFUNCTION")));
		ASSERT_THAT(IsTrue(PlainExecCommand->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("plain Exec currently follows the fork default UFUNCTION callable policy")));
		ASSERT_THAT(IsFalse(PlainExecCommand->HasMetaData(TEXT("CallInEditor")),
			TEXT("plain Exec should not gain CallInEditor metadata")));

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(CallableEditorExecCommand, FUNC_Exec | FUNC_BlueprintCallable),
			TEXT("BlueprintCallable Exec CallInEditor should carry both exec and callable flags")));
		ASSERT_THAT(IsTrue(CallableEditorExecCommand->HasMetaData(TEXT("CallInEditor")),
			TEXT("CallInEditor specifier should be preserved on callable exec functions")));

		ASSERT_THAT(IsTrue(HasAllFunctionFlags(AuthorityEditorAction, FUNC_BlueprintCallable | FUNC_BlueprintAuthorityOnly),
			TEXT("BlueprintAuthorityOnly CallInEditor action should carry callable and authority flags")));
		ASSERT_THAT(IsTrue(AuthorityEditorAction->HasMetaData(TEXT("CallInEditor")),
			TEXT("CallInEditor metadata should coexist with BlueprintAuthorityOnly")));
		ASSERT_THAT(IsFalse(AuthorityEditorAction->HasAnyFunctionFlags(FUNC_Exec),
			TEXT("authority CallInEditor action should not accidentally become Exec")));

		ASSERT_THAT(IsTrue(HiddenEditorExecCommand->HasAnyFunctionFlags(FUNC_Exec),
			TEXT("NotBlueprintCallable Exec should still carry FUNC_Exec")));
		ASSERT_THAT(IsFalse(HiddenEditorExecCommand->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("NotBlueprintCallable should suppress callable even with Exec and CallInEditor")));
		ASSERT_THAT(IsTrue(HiddenEditorExecCommand->HasMetaData(TEXT("CallInEditor")),
			TEXT("CallInEditor metadata should survive NotBlueprintCallable")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("editor/exec/authority UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		struct FInvocationCase
		{
			const TCHAR* FunctionName;
			int32 InputValue;
			int32 ExpectedStoredValue;
		};

		const FInvocationCase InvocationCases[] = {
			{ TEXT("PlainExecCommand"), 10, 11 },
			{ TEXT("CallableEditorExecCommand"), 20, 22 },
			{ TEXT("AuthorityEditorAction"), 30, 33 },
			{ TEXT("HiddenEditorExecCommand"), 38, 42 },
		};

		for (const FInvocationCase& InvocationCase : InvocationCases)
		{
			FReflectedExposureCall ActionInvoker(*TestRunner, Actor, InvocationCase.FunctionName);
			const FString ValidMessage = FString::Printf(TEXT("%s should be reflectively invokable"), InvocationCase.FunctionName);
			ASSERT_THAT(IsTrue(ActionInvoker.IsValid(), *ValidMessage));
			if (!ActionInvoker.IsValid())
			{
				return;
			}
			ActionInvoker.AddParam<int32>(InvocationCase.InputValue);
			const FString CallMessage = FString::Printf(TEXT("%s should execute through reflection"), InvocationCase.FunctionName);
			ASSERT_THAT(IsTrue(ActionInvoker.Call(), *CallMessage));

			FReflectedExposureCall ReadInvoker(*TestRunner, Actor, TEXT("ReadStoredValue"));
			ASSERT_THAT(IsTrue(ReadInvoker.IsValid(), TEXT("ReadStoredValue should be invokable after editor/exec action")));
			if (!ReadInvoker.IsValid())
			{
				return;
			}
			const FString ResultMessage = FString::Printf(TEXT("%s should update StoredValue through its script body"), InvocationCase.FunctionName);
			ASSERT_THAT(AreEqual(InvocationCase.ExpectedStoredValue, ReadInvoker.CallAndReturn<int32>(INDEX_NONE),
				*ResultMessage));
		}
	}
};
}
#endif
