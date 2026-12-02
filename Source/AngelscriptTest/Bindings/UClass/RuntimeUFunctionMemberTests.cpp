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
namespace AngelscriptUFunctionMemberTests
{
    struct FUFunctionMemberFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-ufunction-member")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write UFunction member script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASUFunctionMember_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing UFunction member Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASUFunctionMember_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing UFunction member World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set UFunction member GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FUFunctionMemberFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    // Native-owned initialized parameter memory enters the same ProcessEvent route used by UE.
    struct FReflectedMemberCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedMemberCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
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
    bool HasAllFunctionFlags(const UFunction* Function,EFunctionFlags RequiredFlags){return Function&&Function->HasAllFunctionFlags(RequiredFlags);}

TEST_CLASS_WITH_FLAGS(UFunctionMember,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::WorldContextMetadataReflectsParameterName.
    TEST_METHOD(WorldContextMetadataReflectsParameterName)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionWorldContextActor : AActor
			{
				UFUNCTION(BlueprintCallable, Category="Coverage|WorldContext", meta=(WorldContext="WorldContextObject"))
				int ReadWithWorldContext(UObject WorldContextObject, int Value)
				{
					return Value;
				}
			}
			)AS");
        FUFunctionMemberFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionWorldContextMetadata.as"),TEXT("ACoverageUFunctionWorldContextActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Actor->GetClass():nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("WorldContext metadata actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* ReadWithWorldContext = FindFunctionForTest(ScriptClass, TEXT("ReadWithWorldContext"));
		ASSERT_THAT(IsNotNull(ReadWithWorldContext, TEXT("WorldContext UFUNCTION should be generated")));
		if (ReadWithWorldContext == nullptr)
		{
			return;
		}

		ASSERT_THAT(AreEqual(FString(TEXT("WorldContextObject")), ReadWithWorldContext->GetMetaData(TEXT("WorldContext")),
			TEXT("WorldContext metadata should preserve the context parameter name")));

		FProperty* WorldContextParam = FindParameterForTest(ReadWithWorldContext, TEXT("WorldContextObject"));
		ASSERT_THAT(IsNotNull(WorldContextParam, TEXT("WorldContextObject parameter should be reflected")));
		if (WorldContextParam == nullptr)
		{
			return;
		}

		FObjectProperty* WorldContextObjectProperty = CastField<FObjectProperty>(WorldContextParam);
		ASSERT_THAT(IsNotNull(WorldContextObjectProperty, TEXT("WorldContextObject should reflect as an object property")));
		if (WorldContextObjectProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(AreEqual(UObject::StaticClass(), WorldContextObjectProperty->PropertyClass,
			TEXT("WorldContextObject should preserve the UObject reflected type")));

		FProperty* ReturnValue = FindParameterForTest(ReadWithWorldContext, TEXT("ReturnValue"));
		ASSERT_THAT(IsNotNull(ReturnValue, TEXT("WorldContext UFUNCTION return value should be reflected")));
		if (ReturnValue == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(ReturnValue->HasAnyPropertyFlags(CPF_ReturnParm),
			TEXT("WorldContext UFUNCTION return value should carry CPF_ReturnParm")));
		ASSERT_THAT(IsNotNull(CastField<FIntProperty>(ReturnValue),
			TEXT("WorldContext UFUNCTION return value should reflect as FIntProperty")));
	}
    // Retained source: Legacy/Coverage/AngelscriptCoverageUFunctionTests.cpp::BasicMemberAndConstReflectionCall.
    TEST_METHOD(BasicMemberAndConstReflectionCall)
    {
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageUFunctionBasicActor : AActor
			{
				UPROPERTY()
				int StoredValue = 5;

				UFUNCTION()
				void SetStoredValue(int Value)
				{
					StoredValue = Value;
				}

				UFUNCTION()
				int GetStoredValue() const
				{
					return StoredValue;
				}
			}
			)AS");
        FUFunctionMemberFixture Fixture;
        const bool Started=Fixture.Start(ScriptSource,TEXT("ASCoverageUFunctionBasicMemberConst.as"),TEXT("ACoverageUFunctionBasicActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Actor->GetClass():nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Basic UFUNCTION actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		UFunction* SetStoredValue = FindFunctionForTest(ScriptClass, TEXT("SetStoredValue"));
		UFunction* GetStoredValue = FindFunctionForTest(ScriptClass, TEXT("GetStoredValue"));
		ASSERT_THAT(IsNotNull(SetStoredValue, TEXT("UFUNCTION() class member method should be generated")));
		ASSERT_THAT(IsNotNull(GetStoredValue, TEXT("UFUNCTION() const class member method should be generated")));
		if (SetStoredValue == nullptr || GetStoredValue == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(SetStoredValue->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("Plain UFUNCTION member should be BlueprintCallable through reflection")));
		ASSERT_THAT(IsFalse(SetStoredValue->HasAnyFunctionFlags(FUNC_Const),
			TEXT("Non-const UFUNCTION member should not set FUNC_Const")));
		ASSERT_THAT(IsTrue(GetStoredValue->HasAnyFunctionFlags(FUNC_BlueprintCallable),
			TEXT("Plain const UFUNCTION member should be BlueprintCallable through reflection")));
		ASSERT_THAT(IsTrue(GetStoredValue->HasAnyFunctionFlags(FUNC_Const),
			TEXT("const UFUNCTION member should set FUNC_Const")));

		AActor* Actor = Fixture.Actor;
		ASSERT_THAT(IsNotNull(Actor, TEXT("Basic UFUNCTION actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}

		FReflectedMemberCall SetInvoker(*TestRunner, Actor, TEXT("SetStoredValue"));
		ASSERT_THAT(IsTrue(SetInvoker.IsValid(), TEXT("SetStoredValue should be invokable through reflection")));
		if (!SetInvoker.IsValid())
		{
			return;
		}
		SetInvoker.AddParam<int32>(123);
		ASSERT_THAT(IsTrue(SetInvoker.Call(), TEXT("SetStoredValue reflected invocation should succeed")));

		FReflectedMemberCall GetInvoker(*TestRunner, Actor, TEXT("GetStoredValue"));
		ASSERT_THAT(IsTrue(GetInvoker.IsValid(), TEXT("GetStoredValue should be invokable through reflection")));
		if (!GetInvoker.IsValid())
		{
			return;
		}
		ASSERT_THAT(AreEqual(123, GetInvoker.CallAndReturn<int32>(INDEX_NONE),
			TEXT("const UFUNCTION reflected invocation should return current object state")));
	}
};
}
#endif
