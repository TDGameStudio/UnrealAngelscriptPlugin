#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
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
#include "UObject/SoftObjectPtr.h"
#include "UObject/GarbageCollection.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptRuntimeReferenceValueTests
{
    struct FReferenceValueFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/reference-value-controls")/Id);
        FAngelscriptRuntime Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        AActor* Actor=nullptr;
        FString Error;
        bool Start(const FString& Source,const TCHAR* Filename,const TCHAR* ClassName)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            { Error=TEXT("Could not write reference value script"); return false; }
            FAngelscriptRuntimeStartupRequest Request{true,true}; Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASReferenceValue_")+Id;
            Runtime.Start(Request); Error=Runtime.GetDiagnostic(); if(!Runtime.IsReady()) return false;
            UClass* Class=Runtime.FindScriptClass(ClassName); if(!Class){ Error=TEXT("Missing reference value Actor class"); return false; }
            if(!GEngine){ Error=TEXT("Missing engine"); return false; }
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASReferenceValue_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing reference value World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set reference value GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FReferenceValueFixture()
        {
            if(!World) return;
            if(World->HasBegunPlay()) World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown) World->BeginTearingDown();
            if(Instance) AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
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
struct FBindFixture_RuntimeReferenceValuesTests_ReferenceValues_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using ReferenceValues = FBindFixture_RuntimeReferenceValuesTests_ReferenceValues_0;

    void VerifySource(const TCHAR* Body)
    {
        const FString Source=FString(TEXT("UCLASS() class AReferenceValueActor:AActor { UFUNCTION() int Run(){"))+Body+TEXT("} }");
        FReferenceValueFixture Fixture;
        if(!TestRunner->TestTrue(TEXT("Reference control source must start"),Fixture.Start(Source,TEXT("ReferenceValues.as"),TEXT("AReferenceValueActor")))){TestRunner->AddError(Fixture.Error);return;}
        TestRunner->TestEqual(TEXT("Reference value control result"),CallInt(*TestRunner,Fixture.Actor,TEXT("Run")),42);
    }
    void SoftPathsPreserveOwnedSubobjectText()
    {
        VerifySource(TEXT("FSoftObjectPath First(\"/Game/ReferenceChecks.Asset:OwnedSubobject012345678901234567890123456789\"); FSoftObjectPath Copy=First; if(First.ToString()!=Copy.ToString())return 1; First=FSoftObjectPath(\"/Game/Other.Asset\"); if(Copy.ToString()!=\"/Game/ReferenceChecks.Asset:OwnedSubobject012345678901234567890123456789\")return 2; return 42;"));
    }
    void SoftObjectCopiesRetainPathAfterOriginalReset()
    {
        VerifySource(TEXT("TSoftObjectPtr<UObject> First(FSoftObjectPath(\"/Game/ReferenceChecks.Asset:OwnedSubobject012345678901234567890123456789\")); TSoftObjectPtr<UObject> Copy=First; First.Reset(); if(!First.IsNull())return 1; if(Copy.IsNull())return 2; if(Copy.ToString()!=\"/Game/ReferenceChecks.Asset:OwnedSubobject012345678901234567890123456789\")return 3; return 42;"));
    }
    void SoftClassGetPreservesSubclassIdentity()
    {
        VerifySource(TEXT("TSoftClassPtr<AActor> Value(FSoftObjectPath(\"/Script/Engine.Actor\")); if(Value.IsNull())return 1; TSubclassOf<AActor> Class=Value.Get(); if(Class!=AActor::StaticClass())return 2; if(Value.ToString()!=\"/Script/Engine.Actor\")return 3; return 42;"));
    }
    void WeakCopiesResolveAndResetIndependently()
    {
        VerifySource(TEXT("TWeakObjectPtr<AActor> First=this; TWeakObjectPtr<AActor> Copy=First; if(!First.IsValid())return 1; First=nullptr; if(First.IsValid())return 2; if(!Copy.IsValid())return 3; if(Copy.Get()!=this)return 4; return 42;"));
    }
    void WeakFieldsDoNotRetainDestroyedActorsAcrossGC()
    {
        const FString Source=TEXT("UCLASS() class AReferenceWeakOwner:AActor { UPROPERTY() TWeakObjectPtr<AActor> Saved; UFUNCTION() void Remember(AActor Other){Saved=Other;} UFUNCTION() int State(){if(Saved.IsValid())return 7;return Saved.Get()==nullptr?42:8;} }");
        FReferenceValueFixture Fixture;
        if(!TestRunner->TestTrue(TEXT("Weak owner source must start"),Fixture.Start(Source,TEXT("WeakOwner.as"),TEXT("AReferenceWeakOwner")))){TestRunner->AddError(Fixture.Error);return;}
        AActor* Target=Fixture.World->SpawnActor<AActor>();if(!TestRunner->TestNotNull(TEXT("Weak target must spawn"),Target))return;
        TWeakObjectPtr<AActor> Observer(Target);UFunction* Remember=Fixture.Actor->FindFunction(TEXT("Remember"));if(!TestRunner->TestNotNull(TEXT("Remember must exist"),Remember))return;
        const auto* Input=FindFProperty<FObjectPropertyBase>(Remember,TEXT("Other"));if(!TestRunner->TestNotNull(TEXT("Remember actor input must exist"),Input))return;
        FStructOnScope Parameters(Remember);Input->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(),Target);Fixture.Actor->ProcessEvent(Remember,Parameters.GetStructMemory());
        TestRunner->TestEqual(TEXT("Script weak field resolves its live target"),CallInt(*TestRunner,Fixture.Actor,TEXT("State")),7);
        Input->SetObjectPropertyValue_InContainer(Parameters.GetStructMemory(),nullptr);
        TestRunner->TestTrue(TEXT("Weak target must be destroyed"),Target->Destroy());Target=nullptr;Fixture.World->Tick(LEVELTICK_All,0.016f);
        CollectGarbage(RF_NoFlags,true);
        TestRunner->TestFalse(TEXT("A script weak field must not keep the target alive"),Observer.IsValid());
        TestRunner->TestTrue(TEXT("The weak target was collected rather than cleared"),Observer.IsStale());
        TestRunner->TestEqual(TEXT("Script weak field must become invalid and resolve to null"),CallInt(*TestRunner,Fixture.Actor,TEXT("State")),42);
    }
    void ContainsDefaultsIgnoreCaseOnConstAndTemporaryStrings()
    {
        VerifySource(TEXT("const FString Value=\"MixedCaseAsset\"; if(!Value.Contains(\"case\"))return 1; if(Value.Contains(\"missing\"))return 2; if(!FString(\"TemporaryPath\").Contains(\"path\"))return 3; return 42;"));
    }
    void ContainsAcceptsCaseAndDirectionArguments()
    {
        VerifySource(TEXT("const FString Value=\"MixedCaseAsset\"; if(Value.Contains(\"case\",ESearchCase::CaseSensitive))return 1; if(!Value.Contains(\"Case\",ESearchCase::CaseSensitive,ESearchDir::FromEnd))return 2; if(!Value.Contains(\"asset\",ESearchCase::IgnoreCase,ESearchDir::FromStart))return 3; return 42;"));
    }
    void ContainsPreservesNativeEmptySubstringBehavior()
    {
        VerifySource(TEXT("FString Empty; const FString Value=\"Asset\"; if(!Value.Contains(\"\"))return 1; if(!Empty.Contains(\"\"))return 2; if(Empty.Contains(\"x\"))return 3; return 42;"));
    }
    void UnrelatedValueTypesStillRejectNullInitialization()
    {
        for(const TCHAR* Type:{TEXT("FVector"),TEXT("FName"),TEXT("FSoftObjectPath")})
        {
            const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits),Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/reference-null-boundaries")/Id);
            const FString Source=FString::Printf(TEXT("UCLASS() class ANullValueBoundary:AActor { UFUNCTION() void Run(){%s Value=nullptr;} }"),Type);
            if(!TestRunner->TestTrue(TEXT("Null boundary fixture directory"),IFileManager::Get().MakeDirectory(*Root,true)))return;
            if(!TestRunner->TestTrue(TEXT("Null boundary fixture source"),FFileHelper::SaveStringToFile(Source,*(Root/TEXT("NullBoundary.as")))))return;
            FAngelscriptRuntime Runtime;FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASNullValueBoundary_")+Id;Runtime.Start(Request);
            TestRunner->TestFalse(FString(Type)+TEXT(" must reject nullptr initialization"),Runtime.IsReady());
            TestRunner->TestTrue(FString(Type)+TEXT(" must identify incompatible initialization"),Runtime.GetDiagnostic().Contains(TEXT("incompatible-local-initializer")));
        }
    }
    void ValueSubtypesCannotInstantiateReferenceTemplates()
    {
        for(const TCHAR* Type:{TEXT("TSoftObjectPtr"),TEXT("TSoftClassPtr"),TEXT("TWeakObjectPtr")})
        {
            const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits),Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/reference-invalid-subtypes")/Id);
            const FString Source=FString::Printf(TEXT("struct FInvalidReferenceValue {int Number;} %s<FInvalidReferenceValue> Invalid;"),Type);
            if(!TestRunner->TestTrue(TEXT("Invalid reference fixture directory"),IFileManager::Get().MakeDirectory(*Root,true)))return;
            if(!TestRunner->TestTrue(TEXT("Invalid reference fixture source"),FFileHelper::SaveStringToFile(Source,*(Root/TEXT("InvalidReference.as")))))return;
            FAngelscriptRuntime Runtime;FAngelscriptRuntimeStartupRequest Request{true,true};Request.SourceRoots.Add(Root);Request.ScriptPackageName=TEXT("/Script/ASInvalidReference_")+Id;Runtime.Start(Request);
            TestRunner->TestFalse(FString(Type)+TEXT(" rejects a value subtype"),Runtime.IsReady());
            TestRunner->TestTrue(FString(Type)+TEXT(" reports a declaration failure"),!Runtime.GetDiagnostic().IsEmpty());
        }
    }
};

TEST_CASE("AngelscriptBind.Game.ReferenceValues.SoftPathsPreserveOwnedSubobjectText", "[Game][ReferenceValues]")
{
	FBindFixture_RuntimeReferenceValuesTests_ReferenceValues_0 FixtureInstance;
	FixtureInstance.SoftPathsPreserveOwnedSubobjectText();
}
TEST_CASE("AngelscriptBind.Game.ReferenceValues.SoftObjectCopiesRetainPathAfterOriginalReset", "[Game][ReferenceValues]")
{
	FBindFixture_RuntimeReferenceValuesTests_ReferenceValues_0 FixtureInstance;
	FixtureInstance.SoftObjectCopiesRetainPathAfterOriginalReset();
}
TEST_CASE("AngelscriptBind.Game.ReferenceValues.SoftClassGetPreservesSubclassIdentity", "[Game][ReferenceValues]")
{
	FBindFixture_RuntimeReferenceValuesTests_ReferenceValues_0 FixtureInstance;
	FixtureInstance.SoftClassGetPreservesSubclassIdentity();
}
TEST_CASE("AngelscriptBind.Game.ReferenceValues.WeakCopiesResolveAndResetIndependently", "[Game][ReferenceValues]")
{
	FBindFixture_RuntimeReferenceValuesTests_ReferenceValues_0 FixtureInstance;
	FixtureInstance.WeakCopiesResolveAndResetIndependently();
}
TEST_CASE("AngelscriptBind.Game.ReferenceValues.WeakFieldsDoNotRetainDestroyedActorsAcrossGC", "[Game][ReferenceValues]")
{
	FBindFixture_RuntimeReferenceValuesTests_ReferenceValues_0 FixtureInstance;
	FixtureInstance.WeakFieldsDoNotRetainDestroyedActorsAcrossGC();
}
TEST_CASE("AngelscriptBind.Game.ReferenceValues.ContainsDefaultsIgnoreCaseOnConstAndTemporaryStrings", "[Game][ReferenceValues]")
{
	FBindFixture_RuntimeReferenceValuesTests_ReferenceValues_0 FixtureInstance;
	FixtureInstance.ContainsDefaultsIgnoreCaseOnConstAndTemporaryStrings();
}
TEST_CASE("AngelscriptBind.Game.ReferenceValues.ContainsAcceptsCaseAndDirectionArguments", "[Game][ReferenceValues]")
{
	FBindFixture_RuntimeReferenceValuesTests_ReferenceValues_0 FixtureInstance;
	FixtureInstance.ContainsAcceptsCaseAndDirectionArguments();
}
TEST_CASE("AngelscriptBind.Game.ReferenceValues.ContainsPreservesNativeEmptySubstringBehavior", "[Game][ReferenceValues]")
{
	FBindFixture_RuntimeReferenceValuesTests_ReferenceValues_0 FixtureInstance;
	FixtureInstance.ContainsPreservesNativeEmptySubstringBehavior();
}
TEST_CASE("AngelscriptBind.Game.ReferenceValues.UnrelatedValueTypesStillRejectNullInitialization", "[Game][ReferenceValues]")
{
	FBindFixture_RuntimeReferenceValuesTests_ReferenceValues_0 FixtureInstance;
	FixtureInstance.UnrelatedValueTypesStillRejectNullInitialization();
}
TEST_CASE("AngelscriptBind.Game.ReferenceValues.ValueSubtypesCannotInstantiateReferenceTemplates", "[Game][ReferenceValues]")
{
	FBindFixture_RuntimeReferenceValuesTests_ReferenceValues_0 FixtureInstance;
	FixtureInstance.ValueSubtypesCannotInstantiateReferenceTemplates();
}

}
#endif
