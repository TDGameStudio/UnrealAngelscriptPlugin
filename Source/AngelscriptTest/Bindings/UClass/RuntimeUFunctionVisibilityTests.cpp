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
namespace AngelscriptUFunctionVisibilityTests
{
    struct FUFunctionVisibilityFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-visibility")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction visibility script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionVisibility_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction visibility Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASUFunctionVisibility_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction visibility World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction visibility GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionVisibilityFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    // Native-owned initialized parameter memory enters the same ProcessEvent route used by UE.
    struct FReflectedVisibilityCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedVisibilityCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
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

    FProperty* FindParameterForTest(UFunction* Function,FName Name){return Function?FindFProperty<FProperty>(Function,Name):nullptr;}
    template<typename PropertyType,typename ValueType>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,const TCHAR* Name,ValueType Expected,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),Name):nullptr;
        return Test.TestNotNull(Name,Property)&&Test.TestEqual(Message,Property->GetPropertyValue_InContainer(Object),Expected);
    }

TEST_CLASS_WITH_FLAGS(UFunctionVisibility,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::BlueprintCallableSuppressionAndSpecifierOrderMatrix.
    TEST_METHOD(BlueprintCallableSuppressionAndSpecifierOrderMatrix)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionCallableOrderActor : AActor
			{
				UPROPERTY()
				int StoredValue = 0;

				UFUNCTION(BlueprintCallable, NotBlueprintCallable, Category="Coverage|CallableOrder")
				void CallableThenHidden(int Value)
				{
					StoredValue = Value + 1;
				}

				UFUNCTION(NotBlueprintCallable, BlueprintCallable, Category="Coverage|CallableOrder")
				void HiddenThenCallable(int Value)
				{
					StoredValue = Value + 2;
				}

				UFUNCTION(BlueprintPure, NotBlueprintCallable, Category="Coverage|CallableOrder")
				int PureThenHidden(int Value) const
				{
					return StoredValue + Value + 3;
				}

				UFUNCTION(NotBlueprintCallable, BlueprintPure, Category="Coverage|CallableOrder")
				int HiddenThenPure(int Value) const
				{
					return StoredValue + Value + 4;
				}

				UFUNCTION(NotBlueprintCallable, Exec, Category="Coverage|CallableOrder")
				void HiddenExecCommand(int Value)
				{
					StoredValue = Value + 5;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|CallableOrder")
				int ReadStoredValue() const
				{
					return StoredValue;
				}
			}
			)AS");
        FUFunctionVisibilityFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionCallableSpecifierOrder.as"),TEXT("ACoverageUFunctionCallableOrderActor"));
        if(!Started) TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Actor->GetClass():nullptr;

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("callable specifier order actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* CallableThenHidden = FindFunctionForTest(ScriptClass, TEXT("CallableThenHidden"));
		UFunction* HiddenThenCallable = FindFunctionForTest(ScriptClass, TEXT("HiddenThenCallable"));
		UFunction* PureThenHidden = FindFunctionForTest(ScriptClass, TEXT("PureThenHidden"));
		UFunction* HiddenThenPure = FindFunctionForTest(ScriptClass, TEXT("HiddenThenPure"));
		UFunction* HiddenExecCommand = FindFunctionForTest(ScriptClass, TEXT("HiddenExecCommand"));
		UFunction* ReadStoredValue = FindFunctionForTest(ScriptClass, TEXT("ReadStoredValue"));
		ASSERT_THAT(IsNotNull(CallableThenHidden, TEXT("BlueprintCallable then NotBlueprintCallable function should be generated")));
		ASSERT_THAT(IsNotNull(HiddenThenCallable, TEXT("NotBlueprintCallable then BlueprintCallable function should be generated")));
		ASSERT_THAT(IsNotNull(PureThenHidden, TEXT("BlueprintPure then NotBlueprintCallable function should be generated")));
		ASSERT_THAT(IsNotNull(HiddenThenPure, TEXT("NotBlueprintCallable then BlueprintPure function should be generated")));
		ASSERT_THAT(IsNotNull(HiddenExecCommand, TEXT("NotBlueprintCallable Exec function should be generated")));
		ASSERT_THAT(IsNotNull(ReadStoredValue, TEXT("callable order readback function should be generated")));
		if (CallableThenHidden == nullptr || HiddenThenCallable == nullptr || PureThenHidden == nullptr
			|| HiddenThenPure == nullptr || HiddenExecCommand == nullptr || ReadStoredValue == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsFalse(CallableThenHidden->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("NotBlueprintCallable after BlueprintCallable should suppress FUNC_BlueprintCallable")));
		ASSERT_THAT(IsTrue(HiddenThenCallable->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("BlueprintCallable after NotBlueprintCallable should restore FUNC_BlueprintCallable")));
		ASSERT_THAT(IsFalse(CallableThenHidden->HasAnyFunctionFlags(FUNC_BlueprintPure),
			TEXT("callable suppression should not introduce pure flags")));
		ASSERT_THAT(IsFalse(HiddenThenCallable->HasAnyFunctionFlags(FUNC_BlueprintPure),
			TEXT("callable restoration should not introduce pure flags")));

		ASSERT_THAT(IsFalse(PureThenHidden->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("NotBlueprintCallable after BlueprintPure should suppress callable visibility")));
		ASSERT_THAT(IsTrue(PureThenHidden->HasAnyFunctionFlags(FUNC_BlueprintPure),
			TEXT("NotBlueprintCallable after BlueprintPure should keep FUNC_BlueprintPure")));
		ASSERT_THAT(IsTrue(PureThenHidden->HasAnyFunctionFlags(FUNC_Const),
			TEXT("const pure hidden function should keep FUNC_Const")));
		ASSERT_THAT(IsTrue(HiddenThenPure->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("BlueprintPure after NotBlueprintCallable should restore callable visibility")));
		ASSERT_THAT(IsTrue(HiddenThenPure->HasAnyFunctionFlags(FUNC_BlueprintPure),
			TEXT("BlueprintPure after NotBlueprintCallable should set FUNC_BlueprintPure")));
		ASSERT_THAT(IsTrue(HiddenThenPure->HasAnyFunctionFlags(FUNC_Const),
			TEXT("const pure restored function should keep FUNC_Const")));

		ASSERT_THAT(IsTrue(HiddenExecCommand->HasAnyFunctionFlags(FUNC_Exec),
			TEXT("NotBlueprintCallable Exec should still carry FUNC_Exec")));
		ASSERT_THAT(IsFalse(HiddenExecCommand->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("NotBlueprintCallable Exec should not be BlueprintCallable")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("callable specifier order actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		struct FVoidCallCase
		{
			const TCHAR* FunctionName;
			int32 InputValue;
			int32 ExpectedStoredValue;
		};

		const FVoidCallCase VoidCallCases[] = {
			{ TEXT("CallableThenHidden"), 10, 11 },
			{ TEXT("HiddenThenCallable"), 20, 22 },
			{ TEXT("HiddenExecCommand"), 30, 35 },
		};

		for (const FVoidCallCase& CallCase : VoidCallCases)
		{
			FReflectedVisibilityCall ActionInvoker(*TestRunner, Actor, CallCase.FunctionName);
			const FString ValidMessage = FString::Printf(TEXT("%s should remain reflectively invokable"), CallCase.FunctionName);
			ASSERT_THAT(IsTrue(ActionInvoker.IsValid(), *ValidMessage));
			if (!ActionInvoker.IsValid())
			{
				return;
			}
			ActionInvoker.AddParam<int32>(CallCase.InputValue);
			const FString CallMessage = FString::Printf(TEXT("%s should execute through reflection"), CallCase.FunctionName);
			ASSERT_THAT(IsTrue(ActionInvoker.Call(), *CallMessage));

			FReflectedVisibilityCall ReadInvoker(*TestRunner, Actor, TEXT("ReadStoredValue"));
			ASSERT_THAT(IsTrue(ReadInvoker.IsValid(), TEXT("ReadStoredValue should be invokable after callable-order action")));
			if (!ReadInvoker.IsValid())
			{
				return;
			}
			const FString ResultMessage = FString::Printf(TEXT("%s should update StoredValue"), CallCase.FunctionName);
			ASSERT_THAT(AreEqual(CallCase.ExpectedStoredValue, ReadInvoker.CallAndReturn<int32>(INDEX_NONE),
				*ResultMessage));
		}

		FReflectedVisibilityCall PureThenHiddenInvoker(*TestRunner, Actor, TEXT("PureThenHidden"));
		ASSERT_THAT(IsTrue(PureThenHiddenInvoker.IsValid(), TEXT("PureThenHidden should be reflectively invokable")));
		if (!PureThenHiddenInvoker.IsValid())
		{
			return;
		}
		PureThenHiddenInvoker.AddParam<int32>(4);
		ASSERT_THAT(AreEqual(42, PureThenHiddenInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("PureThenHidden should execute using the latest StoredValue")));

		FReflectedVisibilityCall HiddenThenPureInvoker(*TestRunner, Actor, TEXT("HiddenThenPure"));
		ASSERT_THAT(IsTrue(HiddenThenPureInvoker.IsValid(), TEXT("HiddenThenPure should be reflectively invokable")));
		if (!HiddenThenPureInvoker.IsValid())
		{
			return;
		}
		HiddenThenPureInvoker.AddParam<int32>(5);
		ASSERT_THAT(AreEqual(44, HiddenThenPureInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("HiddenThenPure should execute using the latest StoredValue")));
	}

    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::AccessModifierFunctionFlagMatrix.
    TEST_METHOD(AccessModifierFunctionFlagMatrix)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionAccessActor : AActor
			{
				UPROPERTY()
				int StoredValue = 0;

				UFUNCTION(BlueprintCallable, Category="Coverage|Access")
				private void PrivateCallable(int Value)
				{
					StoredValue += Value;
				}

				UFUNCTION(BlueprintPure, Category="Coverage|Access")
				private int PrivatePureValue() const
				{
					return StoredValue + 1;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Access")
				protected void ProtectedCallable(int Value)
				{
					StoredValue += Value * 10;
				}

				UFUNCTION(BlueprintPure, Category="Coverage|Access")
				protected int ProtectedPureValue() const
				{
					return StoredValue + 2;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Access")
				void PublicCallable(int Value)
				{
					StoredValue += Value * 100;
				}

				UFUNCTION(BlueprintPure, Category="Coverage|Access")
				int PublicPureValue() const
				{
					return StoredValue + 3;
				}

				UFUNCTION(BlueprintCallable, Category="Coverage|Access")
				int CallAccessMatrix()
				{
					PrivateCallable(1);
					ProtectedCallable(2);
					PublicCallable(3);
					return PrivatePureValue() + ProtectedPureValue() + PublicPureValue();
				}
			}
			)AS");
        FUFunctionVisibilityFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionAccessModifierFlags.as"),TEXT("ACoverageUFunctionAccessActor"));
        if(!Started) TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Actor->GetClass():nullptr;

		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("UFUNCTION access-modifier actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* PrivateCallable = FindFunctionForTest(ScriptClass, TEXT("PrivateCallable"));
		UFunction* PrivatePureValue = FindFunctionForTest(ScriptClass, TEXT("PrivatePureValue"));
		UFunction* ProtectedCallable = FindFunctionForTest(ScriptClass, TEXT("ProtectedCallable"));
		UFunction* ProtectedPureValue = FindFunctionForTest(ScriptClass, TEXT("ProtectedPureValue"));
		UFunction* PublicCallable = FindFunctionForTest(ScriptClass, TEXT("PublicCallable"));
		UFunction* PublicPureValue = FindFunctionForTest(ScriptClass, TEXT("PublicPureValue"));
		UFunction* CallAccessMatrix = FindFunctionForTest(ScriptClass, TEXT("CallAccessMatrix"));
		ASSERT_THAT(IsNotNull(PrivateCallable, TEXT("private BlueprintCallable UFUNCTION should still be generated")));
		ASSERT_THAT(IsNotNull(PrivatePureValue, TEXT("private BlueprintPure UFUNCTION should still be generated")));
		ASSERT_THAT(IsNotNull(ProtectedCallable, TEXT("protected BlueprintCallable UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(ProtectedPureValue, TEXT("protected BlueprintPure UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(PublicCallable, TEXT("public BlueprintCallable UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(PublicPureValue, TEXT("public BlueprintPure UFUNCTION should be generated")));
		ASSERT_THAT(IsNotNull(CallAccessMatrix, TEXT("public access-matrix wrapper UFUNCTION should be generated")));
		if (PrivateCallable == nullptr || PrivatePureValue == nullptr || ProtectedCallable == nullptr
			|| ProtectedPureValue == nullptr || PublicCallable == nullptr || PublicPureValue == nullptr || CallAccessMatrix == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsFalse(PrivateCallable->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("private BlueprintCallable UFUNCTION should suppress FUNC_BlueprintCallable")));
		ASSERT_THAT(IsFalse(PrivatePureValue->HasAnyFunctionFlags(FUNC_BlueprintCallable | FUNC_BlueprintPure),
			TEXT("private BlueprintPure UFUNCTION should suppress BlueprintCallable and BlueprintPure flags")));
		ASSERT_THAT(IsTrue(PrivatePureValue->HasAnyFunctionFlags(FUNC_Const),
			TEXT("private const UFUNCTION should keep FUNC_Const")));
		ASSERT_THAT(IsFalse(PrivateCallable->HasMetaData(TEXT("BlueprintProtected")),
			TEXT("private UFUNCTION should not gain BlueprintProtected metadata")));
		ASSERT_THAT(IsTrue(ProtectedCallable->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("protected BlueprintCallable UFUNCTION should remain BlueprintCallable")));
		ASSERT_THAT(IsTrue(ProtectedCallable->HasMetaData(TEXT("BlueprintProtected")),
			TEXT("protected BlueprintCallable UFUNCTION should gain BlueprintProtected metadata")));
		ASSERT_THAT(IsTrue(HasAllFunctionFlags(ProtectedPureValue, FUNC_BlueprintCallable | FUNC_BlueprintPure | FUNC_Const),
			TEXT("protected BlueprintPure const UFUNCTION should keep callable, pure, and const flags")));
		ASSERT_THAT(IsTrue(ProtectedPureValue->HasMetaData(TEXT("BlueprintProtected")),
			TEXT("protected BlueprintPure UFUNCTION should gain BlueprintProtected metadata")));
		ASSERT_THAT(IsTrue(PublicCallable->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("public BlueprintCallable UFUNCTION should keep FUNC_BlueprintCallable")));
		ASSERT_THAT(IsTrue(HasAllFunctionFlags(PublicPureValue, FUNC_BlueprintCallable | FUNC_BlueprintPure | FUNC_Const),
			TEXT("public BlueprintPure const UFUNCTION should keep callable, pure, and const flags")));
		ASSERT_THAT(IsFalse(PublicCallable->HasMetaData(TEXT("BlueprintProtected")),
			TEXT("public UFUNCTION should not gain BlueprintProtected metadata")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("UFUNCTION access-modifier actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedVisibilityCall AccessInvoker(*TestRunner, Actor, TEXT("CallAccessMatrix"));
		ASSERT_THAT(IsTrue(AccessInvoker.IsValid(), TEXT("access-matrix wrapper should be reflectively invokable")));
		if (!AccessInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(969, AccessInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("script-side calls should reach private, protected, and public UFUNCTION implementations")));
		ASSERT_THAT(IsTrue(VerifyByPath<FIntProperty, int32>(*TestRunner, Actor, TEXT("StoredValue"), 321,
			TEXT("access-matrix calls should update shared state through all access levels"))));
	}


};
}
#endif
