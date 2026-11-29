#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "as_scriptengine.h"
#include "as_definitions.h"
#include "as_scriptfunction.h"
#include "Misc/ScopeExit.h"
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

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptTextOptionalTests
{
    struct FTextOptionalFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/text-optional-controls")/Id);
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
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASParameterControl_")+Id)),GetTransientPackage());
            World=Instance->GetWorld(); if(!World){ Error=TEXT("Missing parameter control World"); return false; }
            FURL URL; URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){ Error=TEXT("Could not set parameter control GameMode"); return false; }
            World->InitializeActorsForPlay(URL); if(!World->AreActorsInitialized()) return false;
            Actor=World->SpawnActor<AActor>(Class,FTransform::Identity); if(!Actor||Actor->HasActorBegunPlay()) return false;
            World->BeginPlay(); return Actor->HasActorBegunPlay();
        }
        ~FTextOptionalFixture()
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
    asCScriptFunction* FindControlGlobal(asCScriptEngine& Engine,const char* Name)
    {
        asCScriptFunction* Result=nullptr;
        for(const asCDefinitions* Graph:Engine.GetRegisteredDefinitions())
            for(asCScriptFunction* Function:Graph->GetFunctions())
                if(Function&&!Function->objectType&&Function->name==Name&&Engine.FindPublishedExecutable(Function->GetStableKey()))
                {if(Result&&Result!=Function)return nullptr;Result=Function;}
        return Result;
    }
struct FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using TextOptionalControls = FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0;

    FString Wrap(const TCHAR* Body)
    {return FString(TEXT("USTRUCT() struct FControlPayload { UPROPERTY() int Count=0; UPROPERTY() FString Label; } UCLASS() class ATextOptionalControlActor:AActor { "))+Body+TEXT(" }");}
    void VerifySource(const TCHAR* Body)
    {
        FTextOptionalFixture Fixture;
        if(!TestRunner->TestTrue(TEXT("Native text/optional control must start"),Fixture.Start(Wrap(Body),TEXT("TextOptionalControl.as"),TEXT("ATextOptionalControlActor")))){TestRunner->AddError(Fixture.Error);return;}
        TestRunner->TestEqual(TEXT("Native text/optional control result"),CallInt(*TestRunner,Fixture.Actor,TEXT("Run")),42);
    }
    void TextRoundTripPreservesUnicodeAndEmpty() { VerifySource(TEXT(R"AS(UFUNCTION() int Run(){FText Value=FText::FromString("名字|Text");FText Empty=FText::FromString("");return Value.ToString()=="名字|Text" && Empty.ToString()==""?42:1;})AS")); }
    void TextReturnedStringOwnsItsStorage() { VerifySource(TEXT(R"AS(FString CopyText(){FText Value=FText::FromString("Kept");return Value.ToString();} UFUNCTION() int Run(){FString Copy=CopyText();FText Other=FText::FromString("Changed");return Copy=="Kept" && Other.ToString()=="Changed"?42:1;})AS")); }
    void TextConstInputAndOutputRoundTrip() { VerifySource(TEXT(R"AS(void Fill(FText&out Value){Value=FText::FromString("Out");} int Read(const FText&in Value){return Value.ToString().Len();} UFUNCTION() int Run(){FText Value;Fill(Value);return Read(Value)==3?42:1;})AS")); }
    void OptionalPrimitiveCopyResetAndMutableRead() { VerifySource(TEXT(R"AS(UFUNCTION() int Run(){TOptional<int> Original;Original.Set(19);TOptional<int> Copy(Original);Copy.GetValue()=42;Original.Reset();return !Original.IsSet() && Copy.IsSet() && Copy.GetValue()==42?42:1;})AS")); }
    void OptionalStringCopiesAndReplacementStayIndependent() { VerifySource(TEXT(R"AS(UFUNCTION() int Run(){TOptional<FString> First;First.Set("Original");TOptional<FString> Second;Second=First;First.Set("Changed");Second.GetValue()+="|Copy";return First.GetValue()=="Changed" && Second.GetValue()=="Original|Copy"?42:1;})AS")); }
    void OptionalScriptStructReturnOwnsFields() { VerifySource(TEXT(R"AS(TOptional<FControlPayload> MakePayload(){FControlPayload Payload;Payload.Count=42;Payload.Label="Kept";TOptional<FControlPayload> Value;Value.Set(Payload);return Value;} UFUNCTION() int Run(){TOptional<FControlPayload> First=MakePayload();TOptional<FControlPayload> Second(First);First.GetValue().Label="Changed";First.Reset();return !First.IsSet() && Second.GetValue().Count==42 && Second.GetValue().Label=="Kept"?42:1;})AS")); }
    void OptionalConstReadAndFallback() { VerifySource(TEXT(R"AS(UFUNCTION() int Run(){TOptional<int> Empty;int Fallback=7;TOptional<int> Filled;Filled.Set(35);const TOptional<int> Frozen(Filled);return Empty.Get(Fallback)+Frozen.GetValue();})AS")); }
    void OptionalSelfAssignmentAndAliasedSetKeepValue() { VerifySource(TEXT(R"AS(UFUNCTION() int Run(){TOptional<FString> Value;Value.Set("same");Value.Set(Value.GetValue());Value=Value;return Value.IsSet() && Value.GetValue()=="same"?42:1;})AS")); }
    void OptionalUnsetGetValueRaisesAndContextCanRetry()
    {
        FTextOptionalFixture Fixture;
        const FString Source=Wrap(TEXT(""))+TEXT(" int ReadUnsetOptional(){TOptional<int> Value;return Value.GetValue();} int ReadSetOptional(){TOptional<int> Value;Value.Set(42);return Value.GetValue();}");
        if(!TestRunner->TestTrue(TEXT("Unset optional control must start"),Fixture.Start(Source,TEXT("OptionalException.as"),TEXT("ATextOptionalControlActor")))){TestRunner->AddError(Fixture.Error);return;}
        auto* Engine=static_cast<asCScriptEngine*>(Fixture.Runtime.GetScriptEngine());if(!TestRunner->TestNotNull(TEXT("Runtime engine"),Engine))return;
        asIScriptContext* Context=Engine->CreateContext();if(!TestRunner->TestNotNull(TEXT("Optional exception context"),Context))return;ON_SCOPE_EXIT{Context->Release();};
        auto* Bad=FindControlGlobal(*Engine,"ReadUnsetOptional");auto* Good=FindControlGlobal(*Engine,"ReadSetOptional");
        if(!TestRunner->TestNotNull(TEXT("Unset getter"),Bad)||!TestRunner->TestNotNull(TEXT("Set getter"),Good))return;
        TestRunner->TestEqual(TEXT("Prepare unset getter"),Context->Prepare(Bad),0);
        TestRunner->TestTrue(TEXT("Unset GetValue must raise"),Context->Execute()==asEXECUTION_EXCEPTION);
        TestRunner->TestTrue(TEXT("Unset exception must retain its cause"),FString(UTF8_TO_TCHAR(Context->GetExceptionString()?Context->GetExceptionString():"")).Contains(TEXT("GetValue() called on Optional when not set")));
        TestRunner->TestEqual(TEXT("Reuse exception context"),Context->Prepare(Good),0);
        TestRunner->TestTrue(TEXT("Set getter after exception"),Context->Execute()==asEXECUTION_FINISHED);
        TestRunner->TestEqual(TEXT("Set value after exception"),static_cast<int32>(Context->GetReturnDWord()),42);
        TestRunner->TestTrue(TEXT("Runtime remains ready"),Fixture.Runtime.IsReady());
    }
    void ConstOptionalReferenceRejectsMutation()
    {
        FTextOptionalFixture Fixture;const bool Started=Fixture.Start(Wrap(TEXT("UFUNCTION() void Run(){TOptional<int> Value;Value.Set(1);const TOptional<int> Frozen(Value);Frozen.GetValue()=2;}")),TEXT("OptionalConst.as"),TEXT("ATextOptionalControlActor"));
        TestRunner->TestFalse(TEXT("Const optional getter cannot expose mutable reference"),Started);
        TestRunner->TestTrue(TEXT("Const optional assignment retains diagnostic"),Fixture.Runtime.GetDiagnostic().Contains(TEXT("assignment-requires-modifiable-lvalue")));
    }
    void VerifyFullSource(const FString& Source)
    {
        FTextOptionalFixture Fixture;
        if(!TestRunner->TestTrue(TEXT("Delegate value control must start"),Fixture.Start(Source,TEXT("DelegateValueControl.as"),TEXT("ATextOptionalControlActor")))){TestRunner->AddError(Fixture.Error);return;}
        TestRunner->TestEqual(TEXT("Delegate value control result"),CallInt(*TestRunner,Fixture.Actor,TEXT("Run")),42);
    }
    void OrdinaryDelegatePassesByValueToScriptFunction()
    {
        const FString Source=FString(TEXT("DECLARE_DELEGATE_RetVal_OneParam(int,FControlCallback,int); int AddOne(int Value){return Value+1;} int Use(FControlCallback Handler){return Handler.Execute(41);} "))+Wrap(TEXT("UFUNCTION() int Run(){FControlCallback Handler;Handler.Bind(AddOne);return Use(Handler);}"));
        VerifyFullSource(Source);
    }
    void DynamicDelegateByValueClearLeavesOriginalBound()
    {
        const FString Source=FString(TEXT("DECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int,FControlCallback,int,Value); "))+Wrap(TEXT("UFUNCTION() int AddOne(int Value){return Value+1;} int ClearCopy(FControlCallback Handler){Handler.Clear();return Handler.IsBound()?1:42;} UFUNCTION() int Run(){FControlCallback Original;Original.BindUFunction(this,n\"AddOne\");int Result=ClearCopy(Original);return Result==42 && Original.IsBound() && Original.Execute(41)==42?42:1;}"));
        VerifyFullSource(Source);
    }
    void OptionalScriptStructValueConstructorKeepsOwnCopy()
    { VerifySource(TEXT(R"AS(UFUNCTION() int Run(){FControlPayload Payload;Payload.Count=42;Payload.Label="Kept";TOptional<FControlPayload> Value(Payload);Payload.Label="Changed";return Value.GetValue().Count==42 && Value.GetValue().Label=="Kept"?42:1;})AS")); }
    void RemovedDelegateKeywordStillRejects()
    {
        FTextOptionalFixture Fixture;const bool Started=Fixture.Start(TEXT("delegate int FOldDelegate(int Value); UCLASS() class ATextOptionalControlActor:AActor {}"),TEXT("RemovedDelegate.as"),TEXT("ATextOptionalControlActor"));
        TestRunner->TestFalse(TEXT("Removed delegate keyword must reject"),Started);
        TestRunner->TestTrue(TEXT("Removed keyword diagnostic retained"),Fixture.Runtime.GetDiagnostic().Contains(TEXT("removed-delegate-event-keyword")));
    }
};

TEST_CASE("AngelscriptBind.Game.TextOptionalControls.TextRoundTripPreservesUnicodeAndEmpty", "[Game][TextOptionalControls]")
{
	FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 FixtureInstance;
	FixtureInstance.TextRoundTripPreservesUnicodeAndEmpty();
}
TEST_CASE("AngelscriptBind.Game.TextOptionalControls.TextReturnedStringOwnsItsStorage", "[Game][TextOptionalControls]")
{
	FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 FixtureInstance;
	FixtureInstance.TextReturnedStringOwnsItsStorage();
}
TEST_CASE("AngelscriptBind.Game.TextOptionalControls.TextConstInputAndOutputRoundTrip", "[Game][TextOptionalControls]")
{
	FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 FixtureInstance;
	FixtureInstance.TextConstInputAndOutputRoundTrip();
}
TEST_CASE("AngelscriptBind.Game.TextOptionalControls.OptionalPrimitiveCopyResetAndMutableRead", "[Game][TextOptionalControls]")
{
	FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 FixtureInstance;
	FixtureInstance.OptionalPrimitiveCopyResetAndMutableRead();
}
TEST_CASE("AngelscriptBind.Game.TextOptionalControls.OptionalStringCopiesAndReplacementStayIndependent", "[Game][TextOptionalControls]")
{
	FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 FixtureInstance;
	FixtureInstance.OptionalStringCopiesAndReplacementStayIndependent();
}
TEST_CASE("AngelscriptBind.Game.TextOptionalControls.OptionalScriptStructReturnOwnsFields", "[Game][TextOptionalControls]")
{
	FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 FixtureInstance;
	FixtureInstance.OptionalScriptStructReturnOwnsFields();
}
TEST_CASE("AngelscriptBind.Game.TextOptionalControls.OptionalConstReadAndFallback", "[Game][TextOptionalControls]")
{
	FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 FixtureInstance;
	FixtureInstance.OptionalConstReadAndFallback();
}
TEST_CASE("AngelscriptBind.Game.TextOptionalControls.OptionalSelfAssignmentAndAliasedSetKeepValue", "[Game][TextOptionalControls]")
{
	FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 FixtureInstance;
	FixtureInstance.OptionalSelfAssignmentAndAliasedSetKeepValue();
}
TEST_CASE("AngelscriptBind.Game.TextOptionalControls.OptionalUnsetGetValueRaisesAndContextCanRetry", "[Game][TextOptionalControls]")
{
	FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 FixtureInstance;
	FixtureInstance.OptionalUnsetGetValueRaisesAndContextCanRetry();
}
TEST_CASE("AngelscriptBind.Game.TextOptionalControls.ConstOptionalReferenceRejectsMutation", "[Game][TextOptionalControls]")
{
	FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 FixtureInstance;
	FixtureInstance.ConstOptionalReferenceRejectsMutation();
}
TEST_CASE("AngelscriptBind.Game.TextOptionalControls.OrdinaryDelegatePassesByValueToScriptFunction", "[Game][TextOptionalControls]")
{
	FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 FixtureInstance;
	FixtureInstance.OrdinaryDelegatePassesByValueToScriptFunction();
}
TEST_CASE("AngelscriptBind.Game.TextOptionalControls.DynamicDelegateByValueClearLeavesOriginalBound", "[Game][TextOptionalControls]")
{
	FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 FixtureInstance;
	FixtureInstance.DynamicDelegateByValueClearLeavesOriginalBound();
}
TEST_CASE("AngelscriptBind.Game.TextOptionalControls.OptionalScriptStructValueConstructorKeepsOwnCopy", "[Game][TextOptionalControls]")
{
	FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 FixtureInstance;
	FixtureInstance.OptionalScriptStructValueConstructorKeepsOwnCopy();
}
TEST_CASE("AngelscriptBind.Game.TextOptionalControls.RemovedDelegateKeywordStillRejects", "[Game][TextOptionalControls]")
{
	FBindFixture_RuntimeTextOptionalControlTests_TextOptionalControls_0 FixtureInstance;
	FixtureInstance.RemovedDelegateKeywordStillRejects();
}

}
#endif
