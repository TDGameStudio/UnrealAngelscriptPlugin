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
namespace AngelscriptUFunctionAccessorBoundaryTests
{
    struct FAccessorOrdinaryFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/accessor-ordinary-methods")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write ordinary accessor-named method script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASAccessorOrdinary_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing ordinary accessor-named method Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASAccessorOrdinary_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing ordinary accessor-named method World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set ordinary accessor-named method GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FAccessorOrdinaryFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    // Native-owned initialized parameter memory enters the same ProcessEvent route used by UE.
    struct FReflectedAccessorCall
    {
        FAutomationTestBase& Test;
        UObject* Target=nullptr;
        UFunction* Function=nullptr;
        TUniquePtr<FStructOnScope> Parameters;
        TArray<FProperty*> Inputs;
        int32 NextInput=0;
        bool Valid=false;
        FReflectedAccessorCall(FAutomationTestBase& InTest,UObject* InTarget,FName Name):Test(InTest),Target(InTarget)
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


    struct FDiskCompile
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/accessor-boundary")/Id);
        FAngelscriptRuntime Runtime;
        bool Start(const FString& Source)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/TEXT("AccessorBoundary.as"))))return false;
            FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASAccessorBoundary_")+Id;
            Runtime.Start(Request);return true;
        }
    };

TEST_CLASS_WITH_FLAGS(UFunctionAccessorBoundary,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(DirectAndNestedAccessorRequestsCannotPublish)
    {
        struct FCase{FString Label;FString Marker;FString Source;};
        TArray<FCase> Cases;
        for(const FString Marker:{TEXT("BlueprintGetter"),TEXT("BlueprintSetter")})
        {
            const auto Add=[&](const TCHAR* Label,const FString& Declaration)
            {Cases.Add({FString(Label)+TEXT("/")+Marker,Marker,Declaration});};
            const auto Class=[](const FString& Members){return TEXT("UCLASS()\nclass UAccessorBoundaryObject : UObject\n{\n")+Members+TEXT("\n}\n");};
            Add(TEXT("property-direct"),Class(TEXT("UPROPERTY(")+Marker+TEXT("=Read) int Value;\nUFUNCTION() int Read(){return 1;}")));
            Add(TEXT("function-direct"),Class(TEXT("UFUNCTION(")+Marker+TEXT(") int Read(){return 1;}")));
            Add(TEXT("property-meta"),Class(TEXT("UPROPERTY(Meta=(")+Marker+TEXT("=Read)) int Value;\nUFUNCTION() int Read(){return 1;}")));
            Add(TEXT("function-meta"),Class(TEXT("UFUNCTION(Meta=(")+Marker+TEXT("=Read)) int Read(){return 1;}")));
            Add(TEXT("property-deep-meta"),Class(TEXT("UPROPERTY(Meta=(Extra=(")+Marker+TEXT("=Read))) int Value;\nUFUNCTION() int Read(){return 1;}")));
            Add(TEXT("function-deep-meta"),Class(TEXT("UFUNCTION(Meta=(Extra=(")+Marker+TEXT("=Read))) int Read(){return 1;}")));
            Add(TEXT("class-meta"),TEXT("UCLASS(Meta=(")+Marker+TEXT("=Read))\nclass UAccessorBoundaryObject : UObject {}\n"));
            Add(TEXT("enum-meta"),TEXT("UENUM(Meta=(")+Marker+TEXT("=Read))\nenum EAccessorBoundary {Idle};\n"));
            Add(TEXT("enum-value-meta"),TEXT("UENUM()\nenum EAccessorBoundary\n{\nIdle UMETA(Meta=(")+Marker+TEXT("=Read))\n};\n"));
        }
        Cases.Add({TEXT("property-case-insensitive"),TEXT("blueprintgetter"),TEXT("UCLASS()\nclass UAccessorBoundaryObject : UObject\n{\nUPROPERTY(Meta=(blueprintgetter=Read)) int Value;\nUFUNCTION() int Read(){return 1;}\n}\n")});
        Cases.Add({TEXT("function-case-insensitive"),TEXT("BLUEPRINTSETTER"),TEXT("UCLASS()\nclass UAccessorBoundaryObject : UObject\n{\nUFUNCTION(Meta=(Extra=(BLUEPRINTSETTER))) void Write(int Value){}\n}\n")});
        for(const FCase& Case:Cases)
        {
            FDiskCompile Compile;
            if(!TestRunner->TestTrue(Case.Label+TEXT(" writes source"),Compile.Start(Case.Source)))continue;
            const bool Ready=Compile.Runtime.IsReady();
            const FString Diagnostic=Compile.Runtime.GetDiagnostic();
            const int32 MarkerAt=Case.Source.Find(Case.Marker,ESearchCase::IgnoreCase);
            int32 Line=1;for(int32 I=0;I<MarkerAt;++I)if(Case.Source[I]==TEXT('\n'))++Line;
            TestRunner->AddInfo(FString::Printf(TEXT("AccessorBoundary %s Ready=%d Modules=%d State=%d Diagnostic=%s"),*Case.Label,Ready,Compile.Runtime.GetPublishedModuleCount(),int32(Compile.Runtime.GetState()),*Diagnostic));
            TestRunner->TestFalse(Case.Label+TEXT(" must reject before publication"),Ready);
            TestRunner->TestTrue(Case.Label+TEXT(" retains Failed state"),Compile.Runtime.GetState()==EAngelscriptRuntimeState::Failed);
            TestRunner->TestEqual(Case.Label+TEXT(" publishes no modules"),Compile.Runtime.GetPublishedModuleCount(),0);
            TestRunner->TestNull(Case.Label+TEXT(" exposes no SDK engine"),Compile.Runtime.GetScriptEngine());
            TestRunner->TestNull(Case.Label+TEXT(" exposes no script class"),Compile.Runtime.FindScriptClass(TEXT("UAccessorBoundaryObject")));
            TestRunner->TestTrue(Case.Label+TEXT(" identifies the accessor marker"),Diagnostic.Contains(Case.Marker,ESearchCase::IgnoreCase));
            TestRunner->TestTrue(Case.Label+TEXT(" identifies its source file"),Diagnostic.Contains(TEXT("AccessorBoundary.as")));
            TestRunner->TestTrue(Case.Label+TEXT(" identifies its authored line"),MarkerAt!=INDEX_NONE&&Diagnostic.Contains(FString::Printf(TEXT("(%d:"),Line)));
        }
    }

    TEST_METHOD(OrdinaryMethodsAndMarkerValuesRemainSupported)
    {
        const FString Source=TEXT(R"AS(
UCLASS(Meta=(ToolTip="BlueprintGetter"))
class AAccessorOrdinaryActor : AActor
{
    UPROPERTY(BlueprintReadWrite,Meta=(ToolTip="BlueprintGetter",Custom="BlueprintSetter"))
    int Value=20;
    UPROPERTY() int SetCalls=0;
    UFUNCTION(BlueprintPure,Meta=(DisplayName="BlueprintGetter"))
    int GetValue() const {return Value;}
    UFUNCTION(BlueprintCallable)
    void SetValue(int NewValue){SetCalls+=1;Value=NewValue;}
}
)AS");
        FAccessorOrdinaryFixture Fixture;
        const bool Started=Fixture.Start(Source,TEXT("AccessorOrdinary.as"),TEXT("AAccessorOrdinaryActor"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        ASSERT_THAT(IsTrue(Started));
        if(!Started)return;
        FProperty* Property=Fixture.Actor->GetClass()->FindPropertyByName(TEXT("Value"));
        ASSERT_THAT(IsNotNull(Property));if(!Property)return;
        ASSERT_THAT(IsFalse(Property->HasMetaData(TEXT("BlueprintGetter"))));
        ASSERT_THAT(IsFalse(Property->HasMetaData(TEXT("BlueprintSetter"))));
        ASSERT_THAT(AreEqual(FString(TEXT("BlueprintGetter")),Property->GetMetaData(TEXT("ToolTip"))));
        ASSERT_THAT(AreEqual(FString(TEXT("BlueprintSetter")),Property->GetMetaData(TEXT("Custom"))));
        UFunction* Getter=Fixture.Actor->FindFunction(TEXT("GetValue"));
        ASSERT_THAT(IsNotNull(Getter));if(!Getter)return;
        ASSERT_THAT(AreEqual(FString(TEXT("BlueprintGetter")),Getter->GetMetaData(TEXT("DisplayName"))));
        FReflectedAccessorCall Initial(*TestRunner,Fixture.Actor,TEXT("GetValue"));
        ASSERT_THAT(AreEqual(20,Initial.CallAndReturn<int32>(INDEX_NONE)));
        FReflectedAccessorCall Setter(*TestRunner,Fixture.Actor,TEXT("SetValue"));Setter.AddParam<int32>(35);
        ASSERT_THAT(IsTrue(Setter.Call()));
        FReflectedAccessorCall Updated(*TestRunner,Fixture.Actor,TEXT("GetValue"));
        ASSERT_THAT(AreEqual(35,Updated.CallAndReturn<int32>(INDEX_NONE)));
        ASSERT_THAT(IsTrue((VerifyByPath<FIntProperty,int32>(*TestRunner,Fixture.Actor,TEXT("SetCalls"),1,TEXT("Explicit setter executes once")))));
    }
};
}
#endif
