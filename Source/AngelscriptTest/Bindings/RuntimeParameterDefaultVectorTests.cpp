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
namespace AngelscriptParameterDefaultVectorTests
{
    struct FParameterControlFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/parameter-default-vector-controls")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write parameter control script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASParameterControl_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing parameter control Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASParameterControl_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing parameter control World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set parameter control GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FParameterControlFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) Instance->Shutdown();
            GEngine->ShutdownWorldNetDriver(World); World->DestroyWorld(false); GEngine->DestroyWorldContext(World);
        }
    };

    int32 CallInt(FAutomationTestBase& Test,UObject* Target,const TCHAR* Name)
    {
        UFunction* Function=Target?Target->FindFunction(Name):nullptr;
        if(!Test.TestNotNull(Name,Function))return INDEX_NONE;
        const auto* Return=CastField<FIntProperty>(Function->GetReturnProperty());
        if(!Test.TestNotNull(TEXT("Reference control requires int return"),Return))return INDEX_NONE;
        FStructOnScope Parameters(Function);Target->ProcessEvent(Function,Parameters.GetStructMemory());
        return Return->GetPropertyValue_InContainer(Parameters.GetStructMemory());
    }
TEST_CLASS_WITH_FLAGS(ParameterDefaultVectorControls,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    void VerifyMetadata(const TCHAR* Default,const TCHAR* Expected)
    {
        const FString Source=FString(TEXT("UCLASS() class AParameterControlActor:AActor { UFUNCTION() void ReadName(FName Value = "))+Default+TEXT("){} }");
        FParameterControlFixture Fixture;
        if(!TestRunner->TestTrue(TEXT("FName default control must start"),Fixture.Start(Source,TEXT("NameDefault.as"),TEXT("AParameterControlActor")))){TestRunner->AddError(Fixture.Error);return;}
        UFunction* Function=Fixture.Actor->FindFunction(TEXT("ReadName"));if(!TestRunner->TestNotNull(TEXT("FName default function must exist"),Function))return;
        TestRunner->TestTrue(TEXT("FName default metadata must exist"),Function->HasMetaData(TEXT("CPP_Default_Value")));
        TestRunner->TestEqual(TEXT("FName default metadata must preserve native spelling"),Function->GetMetaData(TEXT("CPP_Default_Value")),FString(Expected));
    }
    void VerifyVectorSource(const TCHAR* Body)
    {
        const FString Source=FString(TEXT("UCLASS() class AParameterControlActor:AActor { "))+Body+TEXT(" }");
        FParameterControlFixture Fixture;
        if(!TestRunner->TestTrue(TEXT("Vector control must start"),Fixture.Start(Source,TEXT("VectorControl.as"),TEXT("AParameterControlActor")))){TestRunner->AddError(Fixture.Error);return;}
        TestRunner->TestEqual(TEXT("Native vector mutation and result"),CallInt(*TestRunner,Fixture.Actor,TEXT("Run")),42);
    }
    TEST_METHOD(NameLiteralDefaultMetadataPreservesText) { VerifyMetadata(TEXT("n\"LiteralName\""),TEXT("LiteralName")); }
    TEST_METHOD(EmptyNameLiteralDefaultUsesNativeNoneSpelling) { VerifyMetadata(TEXT("n\"\""),TEXT("None")); }
    TEST_METHOD(ConstructorNameDefaultMetadataRemainsSupported) { VerifyMetadata(TEXT("FName(\"ConstructorName\")"),TEXT("ConstructorName")); }
    TEST_METHOD(NoneConstantDefaultMetadataRemainsSupported) { VerifyMetadata(TEXT("NAME_None"),TEXT("None")); }
    TEST_METHOD(CompoundAssignmentMutatesReferencedArgument) { VerifyVectorSource(TEXT("void Mutate(FVector&inout Value){Value+=FVector(2.0,3.0,4.0);} UFUNCTION() int Run(){FVector Value(1.0,2.0,3.0);Mutate(Value);return Value.X==3.0 && Value.Y==5.0 && Value.Z==7.0?42:1;}")); }
    TEST_METHOD(NativeAddAssignReturnsAnIndependentValueCopy) { VerifyVectorSource(TEXT("UFUNCTION() int Run(){FVector Value(1.0,2.0,3.0);FVector Copy=Value.opAddAssign(FVector(2.0,3.0,4.0));Copy.X=99.0;if(Value.X!=3.0 || Value.Y!=5.0 || Value.Z!=7.0)return 1;return Copy.X==99.0 && Copy.Y==5.0 && Copy.Z==7.0?42:2;}")); }
    TEST_METHOD(ArrayElementCompoundAssignmentMutatesElement) { VerifyVectorSource(TEXT("UFUNCTION() int Run(){TArray<FVector> Values;Values.Add(FVector(1.0,2.0,3.0));Values[0]+=FVector(2.0,3.0,4.0);return Values[0].X==3.0 && Values[0].Y==5.0 && Values[0].Z==7.0?42:1;}")); }
    TEST_METHOD(ConstVectorStillRejectsCompoundAssignment)
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits),Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/parameter-default-vector-const")/Id);
        const FString Source=TEXT("UCLASS() class AConstVectorControl:AActor { UFUNCTION() void Run(){const FVector Value(1.0,2.0,3.0);Value+=FVector(2.0,3.0,4.0);} }");
        if(!TestRunner->TestTrue(TEXT("Const vector fixture directory"),IFileManager::Get().MakeDirectory(*Root,true))||!TestRunner->TestTrue(TEXT("Const vector fixture source"),FFileHelper::SaveStringToFile(Source,*(Root/TEXT("ConstVector.as")))))return;
        FAngelscriptRuntime Runtime;FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASConstVectorControl_")+Id;Runtime.Start(Request);
        TestRunner->TestFalse(TEXT("Const vector cannot be modified"),Runtime.IsReady());
        TestRunner->TestTrue(TEXT("Const vector rejection must preserve assignment diagnostics"),Runtime.GetDiagnostic().Contains(TEXT("assignment-requires-modifiable-lvalue")));
    }
};
}
#endif
