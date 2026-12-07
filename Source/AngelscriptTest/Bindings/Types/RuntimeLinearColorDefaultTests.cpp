#include "CQTest.h"
#include "Core/AngelscriptBindsInternal.h"
#include "Core/AngelscriptType.h"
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

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS
namespace AngelscriptLinearColorDefaultTests
{
    struct FLinearColorDefaultFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/linear-color-default-controls")/Id);
        FAngelscriptEngine Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write parameter control script"); return false; }
            FAngelscriptEngineStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASLinearColorDefault_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing parameter control Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            Instance->InitializeStandalone(FName(*(TEXT("ASLinearColorDefault_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing parameter control World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set parameter control GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FLinearColorDefaultFixture()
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
    struct FPaletteEntry {const TCHAR* Name;FLinearColor Value;};
    const FPaletteEntry Palette[]={{TEXT("White"),FLinearColor::White},{TEXT("Gray"),FLinearColor::Gray},{TEXT("Black"),FLinearColor::Black},{TEXT("Transparent"),FLinearColor::Transparent},{TEXT("Red"),FLinearColor::Red},{TEXT("Green"),FLinearColor::Green},{TEXT("Blue"),FLinearColor::Blue},{TEXT("Yellow"),FLinearColor::Yellow}};
TEST_CLASS_WITH_FLAGS(LinearColorDefaults,"Angelscript.UnitTest.Runtime",EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    bool FindCapturedUsage(FAngelscriptTypeUsage& Usage)
    {
        FString Error;if(!TestRunner->TestTrue(TEXT("Host collection must be ready"),FAngelscriptBind::EnsureSharedDefinitionsCollection(Error))){TestRunner->AddError(Error);return false;}
        const auto* Host=FAngelscriptBind::GetSharedDefinitionsCollection();if(!TestRunner->TestNotNull(TEXT("Captured Host collection"),Host))return false;
        const auto* Type=Host->GetHostTypeAdapters().Find(TEXT("FLinearColor"));if(!TestRunner->TestNotNull(TEXT("Captured native color adapter"),Type))return false;
        Usage.Type=*Type;return true;
    }
    void VerifyCapturedPalette(bool Spaced)
    {
        FAngelscriptTypeUsage Usage;if(!FindCapturedUsage(Usage))return;
        for(const auto& Entry:Palette)
        {
            const FString Source=FString(Spaced?TEXT("FLinearColor :: "):TEXT("FLinearColor::"))+Entry.Name;FString Metadata;
            TestRunner->TestTrue(Source+TEXT(" must convert through captured native adapter"),Usage.DefaultValue_AngelscriptToUnreal(Source,Metadata));
            TestRunner->TestEqual(Source+TEXT(" captured metadata"),Metadata,Entry.Value.ToString());
        }
    }
    void VerifyRuntimeMetadata(const FString& Default,const FLinearColor& Expected)
    {
        const FString Source=FString(TEXT("UCLASS() class ALinearColorDefaultActor:AActor { UFUNCTION() void ReadColor(FLinearColor Value = "))+Default+TEXT("){} }");
        FLinearColorDefaultFixture Fixture;
        if(!TestRunner->TestTrue(Default+TEXT(" color source must start"),Fixture.Start(Source,TEXT("LinearColorDefault.as"),TEXT("ALinearColorDefaultActor")))){TestRunner->AddError(Fixture.Error);return;}
        UFunction* Function=Fixture.Actor->FindFunction(TEXT("ReadColor"));if(!TestRunner->TestNotNull(TEXT("Color default function"),Function))return;
        TestRunner->TestTrue(Default+TEXT(" metadata must exist"),Function->HasMetaData(TEXT("CPP_Default_Value")));
        TestRunner->TestEqual(Default+TEXT(" Runtime native color metadata"),Function->GetMetaData(TEXT("CPP_Default_Value")),Expected.ToString());
    }
    TEST_METHOD(CapturedAdapterConvertsCompactPaletteConstants) { VerifyCapturedPalette(false); }
    TEST_METHOD(CapturedAdapterRetainsSpacedPaletteConstants) { VerifyCapturedPalette(true); }
    TEST_METHOD(RuntimeConvertsCompactPaletteDefaults) { for(const auto& Entry:Palette)VerifyRuntimeMetadata(FString(TEXT("FLinearColor::"))+Entry.Name,Entry.Value); }
    TEST_METHOD(RuntimeConvertsSpacedPaletteDefaults) { for(const auto& Entry:Palette)VerifyRuntimeMetadata(FString(TEXT("FLinearColor :: "))+Entry.Name,Entry.Value); }
    TEST_METHOD(RuntimeRetainsConstructorDefaultMetadata) { VerifyRuntimeMetadata(TEXT("FLinearColor(0.25,0.5,0.75,1.0)"),FLinearColor(0.25f,0.5f,0.75f,1.0f)); }
    TEST_METHOD(CapturedAdapterRejectsOtherTypesAndUnknownMembers)
    {
        FAngelscriptTypeUsage Usage;if(!FindCapturedUsage(Usage))return;
        for(const TCHAR* Source:{TEXT("FColor::Red"),TEXT("FLinearColor::Missing"),TEXT("Other::FLinearColor::Red")})
        {FString Metadata;TestRunner->TestFalse(FString(Source)+TEXT(" must not convert"),Usage.DefaultValue_AngelscriptToUnreal(Source,Metadata));}
    }
};
}
#endif
