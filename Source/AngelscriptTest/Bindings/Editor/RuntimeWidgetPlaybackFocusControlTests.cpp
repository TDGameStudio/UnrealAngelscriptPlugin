#include "RuntimeWidgetPlaybackFocusTestUtils.h"
#include "AngelscriptInclude.h"
#include "AngelscriptType.h"
#include "Core/AngelscriptEngine.h"

#if WITH_ANGELSCRIPT_TESTS && WITH_DEV_AUTOMATION_TESTS && WITH_EDITOR
namespace AngelscriptWidgetPlaybackFocusTests
{
    const TCHAR* PlaybackSource = TEXT(R"AS(UCLASS()
class UWidgetPlaybackListener : UObject
{
    UPROPERTY() int Started = 0;
    UPROPERTY() int Finished = 0;
    UFUNCTION() void OnStarted() { Started++; }
    UFUNCTION() void OnFinished() { Finished++; }
}
UCLASS()
class UWidgetPlaybackProbe : UUserWidget
{
    UPROPERTY() FWidgetAnimationHandle LastHandle;
    UPROPERTY() FWidgetAnimationHandle CopiedHandle;
    UPROPERTY() FWidgetAnimationDynamicEvent StartedBinding;
    UPROPERTY() FWidgetAnimationDynamicEvent FinishedBinding;
    UPROPERTY() bool bHandleValid = false;
    UPROPERTY() bool bCopiedValid = false;
    UPROPERTY() bool bPlayingBeforePause = false;
    UPROPERTY() bool bPlayingAfterPause = false;
    UPROPERTY() bool bForwardBefore = false;
    UPROPERTY() bool bForwardAfter = false;
    UPROPERTY() float32 TimeAfterSeek = 0.0f;
    UPROPERTY() float32 PauseTime = 0.0f;
    UPROPERTY() FName LastTag;
    UFUNCTION() void BindListeners(UWidgetAnimation Animation, UObject Listener)
    {
        StartedBinding.BindUFunction(Listener, FName("OnStarted"));
        FinishedBinding.BindUFunction(Listener, FName("OnFinished"));
        BindToAnimationStarted(Animation, StartedBinding);
        BindToAnimationFinished(Animation, FinishedBinding);
    }
    UFUNCTION() void ClearLocalBindings()
    {
        StartedBinding.Clear();
        FinishedBinding.Clear();
    }
    UFUNCTION() void PlayControlled(UWidgetAnimation Animation)
    {
        LastHandle = PlayAnimation(Animation, 0.0f, 1, EUMGSequencePlayMode::Forward, 1.0f, true);
        CopiedHandle = LastHandle;
        bHandleValid = LastHandle.IsValid();
        bCopiedValid = CopiedHandle.IsValid();
    }
    UFUNCTION() void PlayDefault(UWidgetAnimation Animation)
    {
        LastHandle = PlayAnimation(Animation);
        CopiedHandle = LastHandle;
        bHandleValid = LastHandle.IsValid();
        bCopiedValid = CopiedHandle.IsValid();
    }
    UFUNCTION() void PlayReverse(UWidgetAnimation Animation)
    {
)AS")
TEXT(R"AS(        LastHandle = PlayAnimation(Animation, 0.75f, 2, EUMGSequencePlayMode::Reverse, 0.5f, false);
        CopiedHandle = LastHandle;
    }
    UFUNCTION() void TagThroughCopy()
    {
        CopiedHandle.SetUserTag(FName("SharedAnimationTag"));
        LastTag = LastHandle.GetUserTag();
    }
    UFUNCTION() void Tune(UWidgetAnimation Animation)
    {
        SetNumLoopsToPlay(Animation, 3);
        SetPlaybackSpeed(Animation, 2.0f);
    }
    UFUNCTION() void ReverseSeekAndPause(UWidgetAnimation Animation)
    {
        bPlayingBeforePause = IsAnimationPlaying(Animation);
        bForwardBefore = IsAnimationPlayingForward(Animation);
        ReverseAnimation(Animation);
        bForwardAfter = IsAnimationPlayingForward(Animation);
        SetAnimationCurrentTime(Animation, 0.625f);
        TimeAfterSeek = GetAnimationCurrentTime(Animation);
        PauseTime = PauseAnimation(Animation);
        bPlayingAfterPause = IsAnimationPlaying(Animation);
    }
    UFUNCTION() void Stop(UWidgetAnimation Animation) { StopAnimation(Animation); }
    UFUNCTION() void UnbindListeners(UWidgetAnimation Animation, UObject Listener)
    {
        FWidgetAnimationDynamicEvent Started(Listener, FName("OnStarted"));
        FWidgetAnimationDynamicEvent Finished(Listener, FName("OnFinished"));
        UnbindFromAnimationStarted(Animation, Started);
        UnbindFromAnimationFinished(Animation, Finished);
    }
    UFUNCTION() void ClearHandles()
    {
        LastHandle = FWidgetAnimationHandle();
        CopiedHandle = FWidgetAnimationHandle();
        bHandleValid = LastHandle.IsValid();
        bCopiedValid = CopiedHandle.IsValid();
        LastTag = LastHandle.GetUserTag();
    }
}
)AS");
    const TCHAR* FocusSource = TEXT(R"AS(UCLASS()
class UWidgetFocusHost : UUserWidget { }
UCLASS()
class UWidgetFocusDriver : UObject
{
    UPROPERTY() bool bHasKeyboardFocus = false;
    UFUNCTION() void Keyboard(UWidget Target) { Target.SetKeyboardFocus(); }
    UFUNCTION() void User(UWidget Target, APlayerController Player) { Target.SetUserFocus(Player); }
    UFUNCTION() void Query(UWidget Target) { bHasKeyboardFocus = Target.HasKeyboardFocus(); }
    UFUNCTION() void UiOnlyDefaults(APlayerController Player) { UWidgetBlueprintLibrary::SetInputMode_UIOnlyEx(Player); }
    UFUNCTION() void UiOnlyExplicit(APlayerController Player, UWidget Target)
    { UWidgetBlueprintLibrary::SetInputMode_UIOnlyEx(Player, Target, EMouseLockMode::LockAlways, true); }
    UFUNCTION() void GameAndUiDefaults(APlayerController Player, UWidget Target)
    { UWidgetBlueprintLibrary::SetInputMode_GameAndUIEx(Player, Target); }
    UFUNCTION() void GameAndUiExplicit(APlayerController Player, UWidget Target)
    { UWidgetBlueprintLibrary::SetInputMode_GameAndUIEx(Player, Target, EMouseLockMode::LockOnCapture, false, true); }
    UFUNCTION() void GameOnlyDefaults(APlayerController Player) { UWidgetBlueprintLibrary::SetInputMode_GameOnly(Player); }
    UFUNCTION() void GameOnlyFlush(APlayerController Player) { UWidgetBlueprintLibrary::SetInputMode_GameOnly(Player, true); }
}
)AS");
    const TCHAR* HostSource = TEXT("UCLASS()\nclass UWidgetPlaybackHostProbe : UObject\n{\n}\n");
    struct FMethodFact { const char* Owner; const char* Name; const char* Return; int32 Parameters; };
    static const FMethodFact PlaybackFocusMethodFacts[] = {
        {"UUserWidget","PlayAnimation","FWidgetAnimationHandle",6},
        {"UUserWidget","StopAnimation","void",1},
        {"UUserWidget","PauseAnimation","float32",1},
        {"UUserWidget","ReverseAnimation","void",1},
        {"UUserWidget","IsAnimationPlaying","bool",1},
        {"UUserWidget","GetAnimationCurrentTime","float32",1},
        {"UUserWidget","SetAnimationCurrentTime","void",2},
        {"UUserWidget","SetNumLoopsToPlay","void",2},
        {"UUserWidget","SetPlaybackSpeed","void",2},
        {"UUserWidget","IsAnimationPlayingForward","bool",1},
        {"UUserWidget","BindToAnimationStarted","void",2},
        {"UUserWidget","BindToAnimationFinished","void",2},
        {"UUserWidget","UnbindFromAnimationStarted","void",2},
        {"UUserWidget","UnbindFromAnimationFinished","void",2},
        {"FWidgetAnimationHandle","IsValid","bool",0},
        {"FWidgetAnimationHandle","GetUserTag","FName",0},
        {"FWidgetAnimationHandle","SetUserTag","void",1},
        {"FWidgetAnimationDynamicEvent","IsBound","bool",0},
        {"FWidgetAnimationDynamicEvent","Clear","void",0},
        {"FWidgetAnimationDynamicEvent","BindUFunction","void",2},
        {"UWidget","SetKeyboardFocus","void",0},
        {"UWidget","HasKeyboardFocus","bool",0},
        {"UWidget","SetUserFocus","void",1}
    };
    bool ReturnType(asIScriptEngine* Sdk,asIScriptFunction* Function,const char* Name)
    {
        asDWORD Flags=0;const int Id=Function->GetReturnTypeId(&Flags);if(Flags!=0)return false;
        if(FCStringAnsi::Strcmp(Name,"void")==0)return Id==asTYPEID_VOID;
        if(FCStringAnsi::Strcmp(Name,"bool")==0)return Id==asTYPEID_BOOL;
        if(FCStringAnsi::Strcmp(Name,"float32")==0)return Id==asTYPEID_FLOAT;
        const auto* Type=Sdk->GetTypeInfoById(Id);return Type&&FCStringAnsi::Strcmp(Type->GetName(),Name)==0;
    }
    bool DelegateProperty(FAutomationTestBase& Test,FWidgetFixture& Fixture,UObject* Object,const TCHAR* Name)
    {
        auto* Owner=FAngelscriptEngine::TryGetByScriptEngine(Fixture.Runtime.GetScriptEngine());
        if(!Test.TestNotNull(TEXT("Exact owning Runtime for native property query"),Owner))return false;
        FAngelscriptEngineScope Scope(*Owner);
        auto* Property=FindFProperty<FDelegateProperty>(Object->GetClass(),Name);
        const auto* SignatureArgument=FindFProperty<FDelegateProperty>(
            UUserWidget::StaticClass()->FindFunctionByName(TEXT("BindToAnimationStarted")),TEXT("Delegate"));
        if(!Test.TestNotNull(TEXT("Published native single-cast event"),Property)
            ||!Test.TestNotNull(TEXT("Native animation event signature argument"),SignatureArgument))return false;
        const auto Usage=FAngelscriptTypeUsage::FromProperty(Property);
        return Test.TestTrue(TEXT("Exact native animation single-cast signature and storage"),
            Property->SignatureFunction==SignatureArgument->SignatureFunction&&Property->GetSize()==sizeof(FScriptDelegate))
            &&Test.TestTrue(TEXT("Published native single-cast property maps back to AS"),Usage.IsValid());
    }
    bool Mode(FAutomationTestBase& Test,FWidgetFixture& Fixture,bool Ignore,EMouseCaptureMode Capture,EMouseLockMode Lock)
    {
        return Test.TestEqual(TEXT("Native viewport ignore-input state"),Fixture.Viewport->IgnoreInput(),Ignore)
            &&Test.TestEqual(TEXT("Native viewport mouse capture"),Fixture.Viewport->GetMouseCaptureMode(),Capture)
            &&Test.TestEqual(TEXT("Native viewport mouse lock"),Fixture.Viewport->GetMouseLockMode(),Lock);
    }
    bool PlaybackProperties(FAutomationTestBase& Test,UClass* Class,UClass* Listener)
    {
        bool Valid=true;
        for(const TCHAR* Name:{TEXT("bHandleValid"),TEXT("bCopiedValid"),TEXT("bPlayingBeforePause"),
            TEXT("bPlayingAfterPause"),TEXT("bForwardBefore"),TEXT("bForwardAfter")})
        {
            Valid&=Test.TestNotNull(Name,FindFProperty<FBoolProperty>(Class,Name));
        }
        for(const TCHAR* Name:{TEXT("PauseTime"),TEXT("TimeAfterSeek")})
        {
            Valid&=Test.TestNotNull(Name,FindFProperty<FFloatProperty>(Class,Name));
        }
        Valid&=Test.TestNotNull(TEXT("Native LastTag property"),FindFProperty<FNameProperty>(Class,TEXT("LastTag")));
        for(const TCHAR* Name:{TEXT("Started"),TEXT("Finished")})
        {
            Valid&=Test.TestNotNull(Name,FindFProperty<FIntProperty>(Listener,Name));
        }
        return Valid;
    }
TEST_CLASS_WITH_FLAGS(WidgetPlaybackFocusControls,"Angelscript.UnitTest.Runtime",
    EAutomationTestFlags::EditorContext|EAutomationTestFlags::EngineFilter)
{
    TEST_METHOD(HostDeclarationsKeepNativeReturnAndParameterTypes)
    {
        FWidgetFixture Fixture;UClass* Class=Fixture.Load(*TestRunner,HostSource,TEXT("UWidgetPlaybackHostProbe"));
        ASSERT_THAT(IsNotNull(Class));auto* Sdk=Fixture.Runtime.GetScriptEngine();ASSERT_THAT(IsNotNull(Sdk));
        bool Complete=true;
        for(const auto& Fact:AngelscriptWidgetPlaybackFocusTests::PlaybackFocusMethodFacts)
        {
            auto* Type=Sdk->GetTypeInfoByName(Fact.Owner);
            const FString Label=FString::Printf(TEXT("Playback/focus Host method %s.%s"),UTF8_TO_TCHAR(Fact.Owner),UTF8_TO_TCHAR(Fact.Name));
            if(!TestRunner->TestNotNull(*Label,Type)){Complete=false;continue;}
            asIScriptFunction* Found=nullptr;
            for(asUINT I=0;I<Type->GetMethodCount();++I)
            {
                auto* Candidate=Type->GetMethodByIndex(I);
                if(Candidate&&FCStringAnsi::Strcmp(Candidate->GetName(),Fact.Name)==0)
                {
                    if(Found){TestRunner->AddError(TEXT("Ambiguous playback/focus Host method"));Complete=false;}
                    Found=Candidate;
                }
            }
            if(!TestRunner->TestNotNull(*Label,Found)){Complete=false;continue;}
            Complete&=TestRunner->TestTrue(*Label,ReturnType(Sdk,Found,Fact.Return)&&Found->GetParamCount()==asUINT(Fact.Parameters));
        }
        for(const auto& Pair:TArray<TPair<FString,int32>>{
            {TEXT("SetInputMode_UIOnlyEx"),4},{TEXT("SetInputMode_GameAndUIEx"),5},{TEXT("SetInputMode_GameOnly"),2}})
        {
            asIScriptFunction* Found=nullptr;
            for(asUINT I=0;I<Sdk->GetGlobalFunctionCount();++I)
            {
                auto* Candidate=Sdk->GetGlobalFunctionByIndex(I);
                if(Candidate&&Pair.Key==UTF8_TO_TCHAR(Candidate->GetName())
                    &&FCStringAnsi::Strcmp(Candidate->GetNamespace(),"UWidgetBlueprintLibrary")==0)
                {
                    if(Found){TestRunner->AddError(TEXT("Ambiguous UWidgetBlueprintLibrary input mode"));Complete=false;}Found=Candidate;
                }
            }
            if(!TestRunner->TestNotNull(*Pair.Key,Found)){Complete=false;continue;}
            Complete&=TestRunner->TestTrue(*Pair.Key,ReturnType(Sdk,Found,"void")&&Found->GetParamCount()==asUINT(Pair.Value));
        }
        auto* HandleType=Sdk->GetTypeInfoByName("FWidgetAnimationHandle");
        auto* EventType=Sdk->GetTypeInfoByName("FWidgetAnimationDynamicEvent");
        if(!TestRunner->TestNotNull(TEXT("Native animation handle Host type"),HandleType))Complete=false;
        else Complete&=TestRunner->TestEqual(TEXT("Handle uses actual native value size"),int32(HandleType->GetSize()),int32(sizeof(FWidgetAnimationHandle)));
        if(!TestRunner->TestNotNull(TEXT("Native animation single-cast Host type"),EventType))Complete=false;
        else Complete&=TestRunner->TestEqual(TEXT("Single-cast uses actual native value size"),int32(EventType->GetSize()),int32(sizeof(FScriptDelegate)));
        ASSERT_THAT(IsTrue(Complete));
        TestRunner->AddInfo(TEXT("Widget playback/focus Host: nativeMethods=23 globalMethods=3 handleReturn=1 float32Returns=2 nativeHandleSize=1 nativeSingleCastSize=1 actualDiskStartup=1"));
    }

    TEST_METHOD(ScriptPlaybackAndDynamicListenersReachRealAnimationState)
    {
        FWidgetFixture Fixture;UClass* Class=Fixture.Load(*TestRunner,PlaybackSource,TEXT("UWidgetPlaybackProbe"));ASSERT_THAT(IsNotNull(Class));
        auto* Player=Fixture.AddPlayer(*TestRunner,0);ASSERT_THAT(IsNotNull(Player));
        UClass* ListenerClass=Fixture.Runtime.FindScriptClass(TEXT("UWidgetPlaybackListener"));ASSERT_THAT(IsNotNull(ListenerClass));
        ASSERT_THAT(IsTrue(PlaybackProperties(*TestRunner,Class,ListenerClass)));
        TStrongObjectPtr<UUserWidget> Widget(CreateWidget<UUserWidget>(Player,Class));
        TStrongObjectPtr<UObject> Listener(NewObject<UObject>(GetTransientPackage(),ListenerClass));ASSERT_THAT(IsNotNull(Widget.Get()));
        ASSERT_THAT(IsNotNull(Listener.Get()));
        auto* Target=Widget->WidgetTree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),TEXT("AnimatedText"));
        Widget->WidgetTree->RootWidget=Target;Target->SetRenderOpacity(0.8f);
        TStrongObjectPtr<UWidgetAnimation> Animation(MakeAnimation(*TestRunner,Widget.Get(),Target));ASSERT_THAT(IsNotNull(Animation.Get()));
        ASSERT_THAT(IsTrue(DelegateProperty(*TestRunner,Fixture,Widget.Get(),TEXT("StartedBinding"))));
        ASSERT_THAT(IsTrue(DelegateProperty(*TestRunner,Fixture,Widget.Get(),TEXT("FinishedBinding"))));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Widget.Get(),TEXT("BindListeners"),{Animation.Get(),Listener.Get()})));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Widget.Get(),TEXT("ClearLocalBindings"))));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Widget.Get(),TEXT("PlayControlled"),{Animation.Get()})));
        auto* Last=Handle(*TestRunner,Widget.Get(),TEXT("LastHandle"));auto* Copy=Handle(*TestRunner,Widget.Get(),TEXT("CopiedHandle"));
        ASSERT_THAT(IsNotNull(Last));ASSERT_THAT(IsNotNull(Copy));
        ASSERT_THAT(IsTrue(Last->IsValid()&&Copy->IsValid()&&Last->GetAnimationState()==Copy->GetAnimationState()));
        ASSERT_THAT(IsTrue(Bool(Widget.Get(),TEXT("bHandleValid"))&&Bool(Widget.Get(),TEXT("bCopiedValid"))));
        ASSERT_THAT(AreEqual(1,Int(Listener.Get(),TEXT("Started"))));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Widget.Get(),TEXT("TagThroughCopy"))));
        ASSERT_THAT(AreEqual(FName(TEXT("SharedAnimationTag")),Last->GetUserTag()));
        ASSERT_THAT(AreEqual(FName(TEXT("SharedAnimationTag")),Value<FNameProperty,FName>(Widget.Get(),TEXT("LastTag"))));
        // Clear the tag before default event bindings (whose tag is None) are used again.
        Last->SetUserTag(NAME_None);
        auto State=Last->PinAnimationState();ASSERT_THAT(IsTrue(State.IsValid()));
        State->Tick(0.25f);
        ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Target->GetRenderOpacity(),0.25f,0.02f)));
        ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Widget->GetAnimationCurrentTime(Animation.Get()),0.25f,0.02f)));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Widget.Get(),TEXT("Tune"),{Animation.Get()})));
        State->Tick(0.5f);
        ASSERT_THAT(IsTrue(Widget->IsAnimationPlaying(Animation.Get())));
        ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Widget->GetAnimationCurrentTime(Animation.Get()),0.25f,0.02f)));
        State->Tick(0.5f);ASSERT_THAT(IsTrue(Widget->IsAnimationPlaying(Animation.Get())));
        State->Tick(0.5f);ASSERT_THAT(IsFalse(Widget->IsAnimationPlaying(Animation.Get())));
        ASSERT_THAT(AreEqual(1,Int(Listener.Get(),TEXT("Finished"))));
        ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Target->GetRenderOpacity(),0.8f,0.001f)));
        State.Reset();
        // Manual state ticking must also drain the native end-of-frame stopped-state cleanup.
        Widget->FlushAnimations();
        ASSERT_THAT(IsTrue(Call(*TestRunner,Widget.Get(),TEXT("PlayDefault"),{Animation.Get()})));
        Last=Handle(*TestRunner,Widget.Get(),TEXT("LastHandle"));ASSERT_THAT(IsNotNull(Last));
        State=Last->PinAnimationState();ASSERT_THAT(IsTrue(State.IsValid()));
        TStrongObjectPtr<UUserWidget> Oracle(CreateWidget<UUserWidget>(Player,Class));ASSERT_THAT(IsNotNull(Oracle.Get()));
        TStrongObjectPtr<UWidgetAnimation> OracleAnimation(MakeAnimation(*TestRunner,Oracle.Get()));ASSERT_THAT(IsNotNull(OracleAnimation.Get()));
        auto OracleHandle=Oracle->PlayAnimation(OracleAnimation.Get());
        auto OracleState=OracleHandle.PinAnimationState();ASSERT_THAT(IsTrue(OracleState.IsValid()));
        Oracle->ReverseAnimation(OracleAnimation.Get());
        Oracle->SetAnimationCurrentTime(OracleAnimation.Get(),0.625f);
        const float OraclePauseTime=Oracle->PauseAnimation(OracleAnimation.Get());
        ASSERT_THAT(IsTrue(Call(*TestRunner,Widget.Get(),TEXT("ReverseSeekAndPause"),{Animation.Get()})));
        ASSERT_THAT(IsTrue(Bool(Widget.Get(),TEXT("bPlayingBeforePause"))&&Bool(Widget.Get(),TEXT("bForwardBefore"))));
        ASSERT_THAT(IsFalse(Bool(Widget.Get(),TEXT("bPlayingAfterPause"))||Bool(Widget.Get(),TEXT("bForwardAfter"))));
        ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Number(Widget.Get(),TEXT("TimeAfterSeek")),0.625f,0.001f)));
        ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Number(Widget.Get(),TEXT("PauseTime")),0.625f,0.001f)));
        // UE 5.8 Pause deliberately reports Stopped; match the actual native path.
        ASSERT_THAT(IsTrue(OracleState->GetPlaybackStatus()==EMovieScenePlayerStatus::Stopped&&!OracleState->IsPlayingForward()));
        ASSERT_THAT(IsTrue(State->GetPlaybackStatus()==OracleState->GetPlaybackStatus()&&State->IsPlayingForward()==OracleState->IsPlayingForward()));
        ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Number(Widget.Get(),TEXT("PauseTime")),OraclePauseTime,0.001f)));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Widget.Get(),TEXT("Stop"),{Animation.Get()})));
        // Stop on the native Stopped pause state is a no-op and emits no finish callback.
        Oracle->StopAnimation(OracleAnimation.Get());
        ASSERT_THAT(IsTrue(OracleState->GetPlaybackStatus()==State->GetPlaybackStatus()));
        ASSERT_THAT(AreEqual(1,Int(Listener.Get(),TEXT("Finished"))));State.Reset();
        Widget->FlushAnimations();
        OracleState.Reset();Oracle->FlushAnimations();
        OracleHandle=Oracle->PlayAnimation(OracleAnimation.Get(),0.75f,2,EUMGSequencePlayMode::Reverse,0.5f,false);
        OracleState=OracleHandle.PinAnimationState();ASSERT_THAT(IsTrue(OracleState.IsValid()));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Widget.Get(),TEXT("PlayReverse"),{Animation.Get()})));
        Last=Handle(*TestRunner,Widget.Get(),TEXT("LastHandle"));ASSERT_THAT(IsNotNull(Last));
        State=Last->PinAnimationState();ASSERT_THAT(IsTrue(State.IsValid()));
        ASSERT_THAT(IsFalse(State->IsPlayingForward()));
        ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Widget->GetAnimationCurrentTime(Animation.Get()),Oracle->GetAnimationCurrentTime(OracleAnimation.Get()),0.001f)));
        State->Tick(0.25f);OracleState->Tick(0.25f);
        ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(Widget->GetAnimationCurrentTime(Animation.Get()),Oracle->GetAnimationCurrentTime(OracleAnimation.Get()),0.001f)));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Widget.Get(),TEXT("Stop"),{Animation.Get()})));
        Oracle->StopAnimation(OracleAnimation.Get());ASSERT_THAT(AreEqual(2,Int(Listener.Get(),TEXT("Finished"))));
        State.Reset();OracleState.Reset();
        Widget->FlushAnimations();Oracle->FlushAnimations();
        ASSERT_THAT(IsTrue(Call(*TestRunner,Widget.Get(),TEXT("UnbindListeners"),{Animation.Get(),Listener.Get()})));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Widget.Get(),TEXT("PlayDefault"),{Animation.Get()})));
        ASSERT_THAT(AreEqual(3,Int(Listener.Get(),TEXT("Started"))));
        ASSERT_THAT(IsTrue(Widget->IsAnimationPlaying(Animation.Get())));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Widget.Get(),TEXT("Stop"),{Animation.Get()})));
        ASSERT_THAT(AreEqual(2,Int(Listener.Get(),TEXT("Finished"))));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Widget.Get(),TEXT("ClearHandles"))));
        ASSERT_THAT(IsFalse(Bool(Widget.Get(),TEXT("bHandleValid"))||Bool(Widget.Get(),TEXT("bCopiedValid"))));
        ASSERT_THAT(AreEqual(NAME_None,Value<FNameProperty,FName>(Widget.Get(),TEXT("LastTag"))));
        TestRunner->AddInfo(TEXT("Widget script playback: nativeReturnHandle=1 copiedState=1 sharedTag=1 nativeSignatures=2 copiedBindings=1 trackEvaluation=1 loops=3 speed=2 reverseSeekPause=1 nativePauseMatches=1 pausedStopHasNoFinish=1 explicitReverseMatchesNative=1 defaults=1 unbind=1 clearHandles=1"));
    }

    TEST_METHOD(AnimationHandlesAndListenersStayWeakAcrossRuntimeRetirementAndGc)
    {
        FWidgetFixture A,B;UClass* ClassA=A.Load(*TestRunner,PlaybackSource,TEXT("UWidgetPlaybackProbe"));
        UClass* ClassB=B.Load(*TestRunner,PlaybackSource,TEXT("UWidgetPlaybackProbe"));
        ASSERT_THAT(IsNotNull(ClassA));ASSERT_THAT(IsNotNull(ClassB));ASSERT_THAT(IsTrue(ClassA!=ClassB));
        auto* Player=A.AddPlayer(*TestRunner,0);ASSERT_THAT(IsNotNull(Player));
        TStrongObjectPtr<UUserWidget> WidgetA(CreateWidget<UUserWidget>(Player,ClassA)),WidgetB(CreateWidget<UUserWidget>(Player,ClassB));
        ASSERT_THAT(IsNotNull(WidgetA.Get()));ASSERT_THAT(IsNotNull(WidgetB.Get()));
        auto* ListenerClassA=A.Runtime.FindScriptClass(TEXT("UWidgetPlaybackListener"));
        auto* ListenerClassB=B.Runtime.FindScriptClass(TEXT("UWidgetPlaybackListener"));
        ASSERT_THAT(IsNotNull(ListenerClassA));ASSERT_THAT(IsNotNull(ListenerClassB));
        ASSERT_THAT(IsTrue(PlaybackProperties(*TestRunner,ClassA,ListenerClassA)));
        ASSERT_THAT(IsTrue(PlaybackProperties(*TestRunner,ClassB,ListenerClassB)));
        TStrongObjectPtr<UObject> ListenerA(NewObject<UObject>(GetTransientPackage(),ListenerClassA));
        TStrongObjectPtr<UObject> ListenerB(NewObject<UObject>(GetTransientPackage(),ListenerClassB));
        TStrongObjectPtr<UWidgetAnimation> AnimationA(MakeAnimation(*TestRunner,WidgetA.Get())),AnimationB(MakeAnimation(*TestRunner,WidgetB.Get()));
        ASSERT_THAT(IsNotNull(AnimationA.Get()));ASSERT_THAT(IsNotNull(AnimationB.Get()));
        ASSERT_THAT(IsTrue(Call(*TestRunner,WidgetA.Get(),TEXT("BindListeners"),{AnimationA.Get(),ListenerA.Get()})));
        ASSERT_THAT(IsTrue(Call(*TestRunner,WidgetB.Get(),TEXT("BindListeners"),{AnimationB.Get(),ListenerB.Get()})));
        ASSERT_THAT(IsTrue(Call(*TestRunner,WidgetA.Get(),TEXT("PlayControlled"),{AnimationA.Get()})));
        ASSERT_THAT(IsTrue(Call(*TestRunner,WidgetB.Get(),TEXT("PlayControlled"),{AnimationB.Get()})));
        auto* HandleA=Handle(*TestRunner,WidgetA.Get(),TEXT("LastHandle"));
        auto* HandleB=Handle(*TestRunner,WidgetB.Get(),TEXT("LastHandle"));
        ASSERT_THAT(IsNotNull(HandleA));ASSERT_THAT(IsNotNull(HandleB));
        FWidgetAnimationHandle WeakHandleA=*HandleA;
        FWidgetAnimationHandle WeakHandleB=*HandleB;
        auto StateB=WeakHandleB.PinAnimationState();ASSERT_THAT(IsTrue(StateB.IsValid()));
        CollectGarbage(RF_NoFlags,true);
        ASSERT_THAT(AreEqual(1,Int(ListenerA.Get(),TEXT("Started"))));ASSERT_THAT(AreEqual(1,Int(ListenerB.Get(),TEXT("Started"))));
        A.Runtime.Stop();A.Runtime.Stop();ASSERT_THAT(IsNull(A.Runtime.GetScriptEngine()));
        WidgetA->StopAnimation(AnimationA.Get());ASSERT_THAT(AreEqual(0,Int(ListenerA.Get(),TEXT("Finished"))));
        StateB->Tick(0.25f);ASSERT_THAT(IsTrue(FMath::IsNearlyEqual(WidgetB->GetAnimationCurrentTime(AnimationB.Get()),0.25f,0.02f)));
        ASSERT_THAT(IsTrue(Call(*TestRunner,WidgetB.Get(),TEXT("Stop"),{AnimationB.Get()})));
        ASSERT_THAT(AreEqual(1,Int(ListenerB.Get(),TEXT("Finished"))));
        TWeakObjectPtr<UObject> WeakListenerA(ListenerA.Get()),WeakListenerB(ListenerB.Get());
        ListenerA.Reset();ListenerB.Reset();CollectGarbage(RF_NoFlags,true);
        ASSERT_THAT(IsFalse(WeakListenerA.IsValid()||WeakListenerB.IsValid()));
        ASSERT_THAT(IsTrue(Call(*TestRunner,WidgetB.Get(),TEXT("PlayDefault"),{AnimationB.Get()})));
        ASSERT_THAT(IsTrue(Call(*TestRunner,WidgetB.Get(),TEXT("Stop"),{AnimationB.Get()})));
        HandleB=Handle(*TestRunner,WidgetB.Get(),TEXT("LastHandle"));ASSERT_THAT(IsNotNull(HandleB));
        WeakHandleB=*HandleB;StateB.Reset();
        TWeakObjectPtr<UUserWidget> WeakWidgetA(WidgetA.Get()),WeakWidgetB(WidgetB.Get());
        AnimationA.Reset();AnimationB.Reset();WidgetA.Reset();WidgetB.Reset();CollectGarbage(RF_NoFlags,true);
        ASSERT_THAT(IsFalse(WeakWidgetA.IsValid()||WeakWidgetB.IsValid()));
        ASSERT_THAT(IsFalse(WeakHandleA.IsValid()||WeakHandleB.IsValid()));
        ASSERT_THAT(IsNull(WeakHandleA.GetAnimationState()));ASSERT_THAT(IsNull(WeakHandleB.GetAnimationState()));
        TestRunner->AddInfo(TEXT("Widget animation lifetime: runtimes=2 nativeHandlesWeak=1 listenersWeak=1 gcAcrossRetirement=1 retiredTargetStops=1 survivorContinues=1 collectedWidgetsReleaseState=1"));
    }

    TEST_METHOD(ScriptFocusAndInputModesReachVirtualSlateAndNativeViewport)
    {
        FWidgetFixture Fixture;UClass* Class=Fixture.Load(*TestRunner,FocusSource,TEXT("UWidgetFocusHost"));ASSERT_THAT(IsNotNull(Class));
        auto* Player=Fixture.AddPlayer(*TestRunner,0);ASSERT_THAT(IsNotNull(Player));
        auto* DriverClass=Fixture.Runtime.FindScriptClass(TEXT("UWidgetFocusDriver"));ASSERT_THAT(IsNotNull(DriverClass));
        ASSERT_THAT(IsNotNull(FindFProperty<FBoolProperty>(DriverClass,TEXT("bHasKeyboardFocus"))));
        TStrongObjectPtr<UObject> Driver(NewObject<UObject>(GetTransientPackage(),DriverClass));
        TStrongObjectPtr<UUserWidget> Widget(CreateWidget<UUserWidget>(Player,Class));ASSERT_THAT(IsNotNull(Widget.Get()));
        UButton* Second=nullptr;UButton* First=AddFocusButtons(*TestRunner,Widget.Get(),Second);ASSERT_THAT(IsNotNull(First));
        FVirtualFocus Focus(Fixture);ASSERT_THAT(IsTrue(Focus.Install(*TestRunner,Widget.Get())));
        ASSERT_THAT(IsTrue(First->TakeWidget()->SupportsKeyboardFocus()&&Second->TakeWidget()->SupportsKeyboardFocus()));
        auto& App=FSlateApplication::Get();FWidgetPath Path;
        ASSERT_THAT(IsTrue(App.GeneratePathToWidgetUnchecked(First->TakeWidget(),Path)));
        ASSERT_THAT(IsTrue(Path.GetWindow()==Focus.Window));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Driver.Get(),TEXT("Keyboard"),{First})));
        ASSERT_THAT(IsTrue(App.GetKeyboardFocusedWidget()==First->GetCachedWidget()));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Driver.Get(),TEXT("Query"),{First})));
        ASSERT_THAT(IsTrue(Bool(Driver.Get(),TEXT("bHasKeyboardFocus"))));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Driver.Get(),TEXT("User"),{Second,Player})));
        const int32 User=App.GetUserIndexForController(Player->GetLocalPlayer()->GetControllerId());
        ASSERT_THAT(IsTrue(App.GetUserFocusedWidget(User)==Second->GetCachedWidget()));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Driver.Get(),TEXT("Query"),{First})));
        ASSERT_THAT(IsFalse(Bool(Driver.Get(),TEXT("bHasKeyboardFocus"))));
        ASSERT_THAT(IsTrue(Press(*TestRunner,Player,Focus.Scene.Get())));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Driver.Get(),TEXT("UiOnlyDefaults"),{Player})));
        ASSERT_THAT(IsTrue(Mode(*TestRunner,Fixture,true,EMouseCaptureMode::NoCapture,EMouseLockMode::DoNotLock)));
        ASSERT_THAT(IsTrue(Player->PlayerInput->IsPressed(EKeys::A)));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Driver.Get(),TEXT("UiOnlyExplicit"),{Player,First})));
        ASSERT_THAT(IsTrue(Mode(*TestRunner,Fixture,true,EMouseCaptureMode::NoCapture,EMouseLockMode::LockAlways)));
        ASSERT_THAT(IsFalse(Player->PlayerInput->IsPressed(EKeys::A)));
        ASSERT_THAT(IsTrue(Player->GetLocalPlayer()->GetSlateOperations().GetUserFocusRecepient()==First->GetCachedWidget()));
        ASSERT_THAT(IsTrue(Press(*TestRunner,Player,Focus.Scene.Get())));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Driver.Get(),TEXT("GameAndUiDefaults"),{Player,Second})));
        ASSERT_THAT(IsTrue(Mode(*TestRunner,Fixture,false,EMouseCaptureMode::CaptureDuringMouseDown,EMouseLockMode::DoNotLock)));
        ASSERT_THAT(IsTrue(Fixture.Viewport->HideCursorDuringCapture()&&Player->PlayerInput->IsPressed(EKeys::A)));
        ASSERT_THAT(IsFalse(Player->ShouldFlushKeysWhenViewportFocusChanges()));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Driver.Get(),TEXT("GameAndUiExplicit"),{Player,Second})));
        ASSERT_THAT(IsTrue(Mode(*TestRunner,Fixture,false,EMouseCaptureMode::CaptureDuringMouseDown,EMouseLockMode::LockOnCapture)));
        ASSERT_THAT(IsFalse(Fixture.Viewport->HideCursorDuringCapture()||Player->PlayerInput->IsPressed(EKeys::A)));
        ASSERT_THAT(IsTrue(Press(*TestRunner,Player,Focus.Scene.Get())));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Driver.Get(),TEXT("GameOnlyDefaults"),{Player})));
        ASSERT_THAT(IsTrue(Mode(*TestRunner,Fixture,false,EMouseCaptureMode::CapturePermanently,EMouseLockMode::LockOnCapture)));
        ASSERT_THAT(IsTrue(Player->ShouldFlushKeysWhenViewportFocusChanges()&&Player->PlayerInput->IsPressed(EKeys::A)));
        ASSERT_THAT(IsTrue(Call(*TestRunner,Driver.Get(),TEXT("GameOnlyFlush"),{Player})));
        ASSERT_THAT(IsFalse(Player->PlayerInput->IsPressed(EKeys::A)));
        TestRunner->AddInfo(TEXT("Widget script focus/input: virtualWindowPath=1 keyboardFocus=1 userFocus=1 query=1 nativeSceneViewport=1 modes=3 defaultsAndExplicit=1 mouseLockCaptureHide=1 pressedKeyFlush=1 physicalInputClaimed=0"));
    }

    TEST_METHOD(SeparateWorldInputModesAndRetiredFocusRoutesPreserveSurvivingRuntime)
    {
        FWidgetFixture A,B;UClass* ClassA=A.Load(*TestRunner,FocusSource,TEXT("UWidgetFocusHost"));
        UClass* ClassB=B.Load(*TestRunner,FocusSource,TEXT("UWidgetFocusHost"));
        ASSERT_THAT(IsNotNull(ClassA));ASSERT_THAT(IsNotNull(ClassB));ASSERT_THAT(IsTrue(ClassA!=ClassB));
        auto* PlayerA=A.AddPlayer(*TestRunner,0);auto* PlayerB=B.AddPlayer(*TestRunner,0);
        ASSERT_THAT(IsNotNull(PlayerA));ASSERT_THAT(IsNotNull(PlayerB));ASSERT_THAT(IsTrue(A.World!=B.World));
        auto* DriverClassA=A.Runtime.FindScriptClass(TEXT("UWidgetFocusDriver"));auto* DriverClassB=B.Runtime.FindScriptClass(TEXT("UWidgetFocusDriver"));
        ASSERT_THAT(IsNotNull(DriverClassA));ASSERT_THAT(IsNotNull(DriverClassB));
        TStrongObjectPtr<UObject> DriverA(NewObject<UObject>(GetTransientPackage(),DriverClassA)),DriverB(NewObject<UObject>(GetTransientPackage(),DriverClassB));
        TStrongObjectPtr<UUserWidget> WidgetA(CreateWidget<UUserWidget>(PlayerA,ClassA)),WidgetB(CreateWidget<UUserWidget>(PlayerB,ClassB));
        ASSERT_THAT(IsNotNull(WidgetA.Get()));ASSERT_THAT(IsNotNull(WidgetB.Get()));
        UButton* OtherA=nullptr;UButton* OtherB=nullptr;
        auto* TargetA=AddFocusButtons(*TestRunner,WidgetA.Get(),OtherA);auto* TargetB=AddFocusButtons(*TestRunner,WidgetB.Get(),OtherB);
        ASSERT_THAT(IsNotNull(TargetA));ASSERT_THAT(IsNotNull(TargetB));
        FVirtualFocus FocusA(A),FocusB(B);ASSERT_THAT(IsTrue(FocusA.Install(*TestRunner,WidgetA.Get())));
        ASSERT_THAT(IsTrue(FocusB.Install(*TestRunner,WidgetB.Get())));
        ASSERT_THAT(IsTrue(Call(*TestRunner,DriverA.Get(),TEXT("UiOnlyExplicit"),{PlayerA,TargetA})));
        ASSERT_THAT(IsTrue(Call(*TestRunner,DriverB.Get(),TEXT("GameAndUiExplicit"),{PlayerB,TargetB})));
        ASSERT_THAT(IsTrue(Mode(*TestRunner,A,true,EMouseCaptureMode::NoCapture,EMouseLockMode::LockAlways)));
        ASSERT_THAT(IsTrue(Mode(*TestRunner,B,false,EMouseCaptureMode::CaptureDuringMouseDown,EMouseLockMode::LockOnCapture)));
        ASSERT_THAT(IsTrue(Call(*TestRunner,DriverA.Get(),TEXT("Keyboard"),{TargetA})));
        ASSERT_THAT(IsTrue(FSlateApplication::Get().GetKeyboardFocusedWidget()==TargetA->GetCachedWidget()));
        ASSERT_THAT(IsTrue(Call(*TestRunner,DriverB.Get(),TEXT("Keyboard"),{TargetB})));
        ASSERT_THAT(IsTrue(FSlateApplication::Get().GetKeyboardFocusedWidget()==TargetB->GetCachedWidget()));
        A.Runtime.Stop();A.Runtime.Stop();CollectGarbage(RF_NoFlags,true);
        ASSERT_THAT(IsTrue(Call(*TestRunner,DriverA.Get(),TEXT("Keyboard"),{TargetA})));
        ASSERT_THAT(IsTrue(Call(*TestRunner,DriverA.Get(),TEXT("GameOnlyDefaults"),{PlayerA})));
        ASSERT_THAT(IsTrue(FSlateApplication::Get().GetKeyboardFocusedWidget()==TargetB->GetCachedWidget()));
        ASSERT_THAT(IsTrue(Mode(*TestRunner,A,true,EMouseCaptureMode::NoCapture,EMouseLockMode::LockAlways)));
        ASSERT_THAT(IsTrue(Call(*TestRunner,DriverB.Get(),TEXT("User"),{OtherB,PlayerB})));
        ASSERT_THAT(IsTrue(FSlateApplication::Get().GetKeyboardFocusedWidget()==OtherB->GetCachedWidget()));
        ASSERT_THAT(IsTrue(Call(*TestRunner,DriverB.Get(),TEXT("GameOnlyDefaults"),{PlayerB})));
        ASSERT_THAT(IsTrue(Mode(*TestRunner,B,false,EMouseCaptureMode::CapturePermanently,EMouseLockMode::LockOnCapture)));
        ASSERT_THAT(IsTrue(Mode(*TestRunner,A,true,EMouseCaptureMode::NoCapture,EMouseLockMode::LockAlways)));
        TestRunner->AddInfo(TEXT("Widget focus/input lifetime: runtimes=2 worlds=2 nativeViewports=2 perViewportModesIndependent=1 processUserFocusMovesBetweenWindows=1 retiredCallsNoEffect=1 survivorContinues=1 gcAcrossStop=1"));
    }
};
}
#endif
