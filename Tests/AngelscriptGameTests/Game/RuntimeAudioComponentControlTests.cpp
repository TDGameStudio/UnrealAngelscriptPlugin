#include "BindTestHarness.h"
#include "Game/HeadlessGameWorld.h"
#include "Core/AngelscriptEngine.h"
#include "Components/ActorComponent.h"
#include "Components/ArrowComponent.h"
#include "Components/AudioComponent.h"
#include "Components/InputComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Guid.h"
#include "Misc/Paths.h"
#include "Sound/AudioBus.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"
#include "Sound/SoundConcurrency.h"
#include "Sound/SoundSourceBus.h"
#include "Sound/SoundSubmix.h"
#include "Sound/SoundWave.h"
#include "UObject/Class.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptAudioComponentControlTests
{
    struct FAudioComponentFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/audio-component-controls")/Id);
        FAngelscriptEngine Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASAudioComponentControls_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASAudioComponentControls_")+Id)),GetTransientPackage());
            World=Instance->GetWorld();if(!World){Error=TEXT("Missing initialized World");return false;}
            FURL URL;URL.AddOption(TEXT("game=/Script/Engine.GameModeBase"));
            if(!World->SetGameMode(URL)){Error=TEXT("Could not set component World GameMode");return false;}
            World->InitializeActorsForPlay(URL);return World->AreActorsInitialized();
        }
        AActor* Spawn(UClass* Class)
        {return Class&&CreateWorld()?World->SpawnActor<AActor>(Class,FTransform::Identity):nullptr;}
        void BeginPlay(){if(World&&!World->HasBegunPlay())World->BeginPlay();}
        void TickWorld(float DeltaTime,int32 Count)
        {for(int32 Index=0;Index<Count;++Index){++GFrameCounter;World->Tick(LEVELTICK_All,DeltaTime);}}
        ~FAudioComponentFixture()
        {
            if(!World)return;
            if(World->HasBegunPlay())World->EndPlay(EEndPlayReason::Quit);
            if(!World->bIsTearingDown)World->BeginTearingDown();
            if(Instance)AngelscriptBindTests::ShutdownHeadlessGameInstance(Instance);
            GEngine->ShutdownWorldNetDriver(World);World->DestroyWorld(false);GEngine->DestroyWorldContext(World);
        }
    };
    template<typename PropertyType,typename ValueType>
    bool VerifyByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,const ValueType& Expected,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),FName(*FString(Path))):nullptr;
        return Test.TestNotNull(Message,Property)&&Test.TestEqual(Message,Property->GetPropertyValue_InContainer(Object),Expected);
    }
    bool ExpectBoolByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,bool Expected,const TCHAR* Message)
    {return VerifyByPath<FBoolProperty,bool>(Test,Object,Path,Expected,Message);}
    bool ExpectIntByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,int32 Expected,const TCHAR* Message)
    {return VerifyByPath<FIntProperty,int32>(Test,Object,Path,Expected,Message);}
    bool ReadObjectByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,UObject*& Out,const TCHAR* Message)
    {
        Out=nullptr;
        const auto* Property=Object?FindFProperty<FObjectPropertyBase>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(Message,Property))return false;
        Out=Property->GetObjectPropertyValue_InContainer(Object);return true;
    }
    bool ExpectComponentRegisteredByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,bool Expected,const TCHAR* Message)
    {
        UObject* Value=nullptr;if(!ReadObjectByPath(Test,Object,Path,Value,Message))return false;
        UActorComponent* Component=Cast<UActorComponent>(Value);
        return Test.TestNotNull(*FString::Printf(TEXT("Property '%.*s' should contain an actor component"),Path.Len(),Path.GetData()),Component)&&Test.TestEqual(Message,Component->IsRegistered(),Expected);
    }

    bool ReadIntByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,int32& Out,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<FIntProperty>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(Message,Property))return false;
        Out=Property->GetPropertyValue_InContainer(Object);return true;
    }
    void DispatchComponentTick(UActorComponent& Component,float DeltaTime,int32 Count)
    {for(int32 Index=0;Index<Count;++Index)Component.TickComponent(DeltaTime,LEVELTICK_All,&Component.PrimaryComponentTick);}
    struct FAudioComponentWorld
    {
        FAudioComponentFixture& Fixture;
        explicit FAudioComponentWorld(FAudioComponentFixture& In):Fixture(In){}
        bool IsValid(){return Fixture.CreateWorld();}
        AActor* SpawnActorOfClass(UClass* Class){return Fixture.Spawn(Class);}
        void BeginPlay(AActor&){Fixture.BeginPlay();}
        void DestroyAndDrain(AActor& Actor){Actor.Destroy();Fixture.TickWorld(0.0f,1);}
    };
    struct FNativeVoidInvoker
    {
        FAutomationTestBase& Test;UObject* Object;UFunction* Function;
        FNativeVoidInvoker(FAutomationTestBase& InTest,UObject* InObject,FName Name)
            :Test(InTest),Object(InObject),Function(InObject?InObject->FindFunction(Name):nullptr){}
        bool IsValid()const{return Object&&Function&&Function->NumParms==0;}
        bool Call(){if(!IsValid())return false;Object->ProcessEvent(Function,nullptr);return true;}
    };
    bool RejectOriginalSource(FAutomationTestBase& Test,const TCHAR* Label,const FString& Source,const TArray<FString>& Diagnostics,bool ClassGenErrors)
    {
        if(ClassGenErrors)Test.AddExpectedError(TEXT("Angelscript: An error was encountered during angelscript hot reload. Keeping old angelscript code active."),EAutomationExpectedErrorFlags::Contains,1);
        FAudioComponentFixture Candidate;
        const bool Ready=Candidate.Load(Source,TEXT("ComponentBoundary.as"));
        Test.AddInfo(FString::Printf(TEXT("Original component boundary [%s] Ready=%d State=%d Diagnostic=%s"),Label,Ready,static_cast<int32>(Candidate.Runtime.GetState()),*Candidate.Error));
        bool Passed=Test.TestFalse(TEXT("Original unsupported component source must fail"),Ready);
        Passed=Test.TestEqual(TEXT("Rejected Runtime state"),Candidate.Runtime.GetState(),EAngelscriptEngineState::Failed)&&Passed;
        Passed=Test.TestEqual(TEXT("Rejected source discovered"),Candidate.Runtime.GetDiscoveredSourceCount(),1)&&Passed;
        Passed=Test.TestEqual(TEXT("Rejected source cannot publish a module"),Candidate.Runtime.GetPublishedModuleCount(),0)&&Passed;
        Passed=Test.TestNull(TEXT("Rejected source cannot expose an engine"),Candidate.Runtime.GetScriptEngine())&&Passed;
        for(const FString& Diagnostic:Diagnostics)Passed=Test.TestTrue(*FString::Printf(TEXT("Original boundary diagnostic: %s"),*Diagnostic),Candidate.Error.Contains(Diagnostic))&&Passed;
        return Passed;
    }

    template<typename PropertyType,typename ValueType>
    bool GetByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,ValueType& Out)
    {
        const auto* Property=Object?FindFProperty<PropertyType>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(*FString(Path),Property))return false;
        Out=Property->GetPropertyValue_InContainer(Object);return true;
    }
    int32 CountRegisteredComponentsByClass(const AActor* Actor,const UClass* Class)
    {
        int32 Count=0;if(!Actor||!Class)return Count;
        for(UActorComponent* Component:Actor->GetComponents())if(Component&&Component->IsRegistered()&&Component->IsA(Class))++Count;
        return Count;
    }

    template<typename StructType>
    bool ReadStructByPath(FAutomationTestBase& Test,UObject* Object,FStringView Path,StructType& Out,const TCHAR* Message)
    {
        const auto* Property=Object?FindFProperty<FStructProperty>(Object->GetClass(),FName(*FString(Path))):nullptr;
        if(!Test.TestNotNull(Message,Property)||!Test.TestTrue(Message,Property->Struct==TBaseStructure<StructType>::Get()))return false;
        Out=*Property->ContainerPtrToValuePtr<StructType>(Object);return true;
    }

    const TCHAR* ControlSource=TEXT(R"AS(
UCLASS()
class AAudioControlActor : AActor
{
    UPROPERTY(DefaultComponent, RootComponent) USceneComponent Root;
    UPROPERTY(DefaultComponent, Attach=Root) UAudioComponent Audio;
    UPROPERTY(DefaultComponent, Attach=Root) UAudioComponent Other;
    UPROPERTY() USoundBase InputSound;
    UPROPERTY() USoundAttenuation InputAttenuation;
    UPROPERTY() bool PlayingAfter = true;
    UFUNCTION() void Scalars()
    {
        Audio.SetVolumeMultiplier(0.25f); Audio.SetPitchMultiplier(1.5f);
        Audio.SetUISound(true); Audio.SetPaused(true);
    }
    UFUNCTION() void ScalarReset()
    {
        Audio.SetVolumeMultiplier(0.875f); Audio.SetPitchMultiplier(0.75f);
        Audio.SetUISound(false); Audio.SetPaused(false);
    }
    UFUNCTION() void Parameters()
    {
        Audio.SetBoolParameter(FName("Enabled"),true);
        Audio.SetIntParameter(FName("Count"),123456);
        Audio.SetFloatParameter(FName("Gain"),0.75f);
    }
    UFUNCTION() void UpdateParameters()
    {
        Audio.SetBoolParameter(FName("Enabled"),false);
        Audio.SetIntParameter(FName("Count"),-123456);
        Audio.SetFloatParameter(FName("Gain"),-0.125f);
        Other.SetBoolParameter(FName("Enabled"),true);
        Other.SetIntParameter(FName("Count"),42);
        Other.SetFloatParameter(FName("Gain"),0.5f);
    }
    UFUNCTION() void ApplyRouting()
    {
        Audio.SetSound(InputSound); Audio.SetAttenuationSettings(InputAttenuation);
    }
    UFUNCTION() void NoSoundControls()
    {
        Audio.Play();
        Audio.FadeIn(0.01f);
        Audio.AdjustVolume(0.01f,0.25f);
        Audio.FadeOut(0.01f,0.0f);
        Audio.FadeIn(0.02f,0.5f,0.0f,EAudioFaderCurve::SCurve);
        Audio.AdjustVolume(0.02f,0.25f,EAudioFaderCurve::Logarithmic);
        Audio.FadeOut(0.02f,0.0f,EAudioFaderCurve::Sin);
        Audio.SetLowPassFilterEnabled(true); Audio.SetLowPassFilterFrequency(1200.0f);
        Audio.SetHighPassFilterEnabled(true); Audio.SetHighPassFilterFrequency(300.0f);
        Audio.Stop(); PlayingAfter=Audio.IsPlaying();
    }
}
)AS");
    struct FProbes
    {
        AActor* Actor=nullptr;
        UAudioComponent* Audio=nullptr;
        UAudioComponent* Other=nullptr;
    };
    bool LoadProbes(FAutomationTestBase& Test,FAudioComponentFixture& Fixture,FProbes& Out)
    {
        if(!Fixture.Load(ControlSource,TEXT("AudioComponentControls.as"))){Test.AddError(Fixture.Error);return false;}
        Out.Actor=Fixture.Spawn(Fixture.Runtime.FindScriptClass(TEXT("AAudioControlActor")));
        if(!Test.TestNotNull(TEXT("Native spawned audio actor"),Out.Actor))return false;
        UObject* Value=nullptr;if(!ReadObjectByPath(Test,Out.Actor,TEXT("Audio"),Value,TEXT("Audio component property")))return false;
        Out.Audio=Cast<UAudioComponent>(Value);
        if(!ReadObjectByPath(Test,Out.Actor,TEXT("Other"),Value,TEXT("Other audio component property")))return false;
        Out.Other=Cast<UAudioComponent>(Value);
        if(!Test.TestNotNull(TEXT("Native audio component"),Out.Audio)||!Test.TestNotNull(TEXT("Independent audio component"),Out.Other))return false;
        Fixture.BeginPlay();return true;
    }
    bool Call(FAutomationTestBase& Test,AActor* Actor,const TCHAR* Name)
    {return Test.TestTrue(Name,FNativeVoidInvoker(Test,Actor,FName(Name)).Call());}
    bool SetObject(FAutomationTestBase& Test,AActor* Actor,const TCHAR* Name,UObject* Value)
    {
        const auto* Property=FindFProperty<FObjectPropertyBase>(Actor->GetClass(),Name);
        if(!Test.TestNotNull(Name,Property))return false;
        if(Value&&!Test.TestTrue(TEXT("Routing input type"),Value->IsA(Property->PropertyClass)))return false;
        Property->SetObjectPropertyValue_InContainer(Actor,Value);return true;
    }
    void ExpectParameters(FAutomationTestBase& Test,UAudioComponent& Audio,bool Enabled,int32 Count,float Gain)
    {
        const auto& Parameters=Audio.GetInstanceParameters();
        Test.TestEqual(TEXT("Named updates merge without duplicate entries"),Parameters.Num(),3);
        const auto* Bool=Parameters.FindByPredicate([](const FAudioParameter& P){return P.ParamName==TEXT("Enabled");});
        const auto* Int=Parameters.FindByPredicate([](const FAudioParameter& P){return P.ParamName==TEXT("Count");});
        const auto* Float=Parameters.FindByPredicate([](const FAudioParameter& P){return P.ParamName==TEXT("Gain");});
        if(Test.TestNotNull(TEXT("Native Boolean parameter"),Bool))
        {Test.TestEqual(TEXT("Boolean type"),static_cast<int32>(Bool->ParamType),static_cast<int32>(EAudioParameterType::Boolean));Test.TestEqual(TEXT("Native Boolean payload"),Bool->BoolParam,Enabled);}
        if(Test.TestNotNull(TEXT("Native integer parameter"),Int))
        {Test.TestEqual(TEXT("Integer type"),static_cast<int32>(Int->ParamType),static_cast<int32>(EAudioParameterType::Integer));Test.TestEqual(TEXT("Native signed integer payload"),Int->IntParam,Count);}
        if(Test.TestNotNull(TEXT("Native float parameter"),Float))
        {Test.TestEqual(TEXT("Float type"),static_cast<int32>(Float->ParamType),static_cast<int32>(EAudioParameterType::Float));Test.TestEqual(TEXT("Native float32 payload"),Float->FloatParam,Gain);}
    }
struct FBindFixture_RuntimeAudioComponentControlTests_AudioComponentControls_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using AudioComponentControls = FBindFixture_RuntimeAudioComponentControlTests_AudioComponentControls_0;

    void ScalarControlsWriteNativeStateAndKeepInstancesSeparate()
    {
        FAudioComponentFixture Fixture;FProbes P;if(!LoadProbes(*TestRunner,Fixture,P))return;
        const float OtherVolume=P.Other->VolumeMultiplier,OtherPitch=P.Other->PitchMultiplier;
        const bool OtherUI=P.Other->bIsUISound,OtherPause=P.Other->bIsPaused;
        ASSERT_THAT(IsTrue(Call(*TestRunner,P.Actor,TEXT("Scalars"))));
        ASSERT_THAT(IsNear(0.25f,P.Audio->VolumeMultiplier,0.000001f));ASSERT_THAT(IsNear(1.5f,P.Audio->PitchMultiplier,0.000001f));
        ASSERT_THAT(IsTrue(P.Audio->bIsUISound));ASSERT_THAT(IsTrue(P.Audio->bIsPaused));
        ASSERT_THAT(IsTrue(Call(*TestRunner,P.Actor,TEXT("ScalarReset"))));
        ASSERT_THAT(IsNear(0.875f,P.Audio->VolumeMultiplier,0.000001f));ASSERT_THAT(IsNear(0.75f,P.Audio->PitchMultiplier,0.000001f));
        ASSERT_THAT(IsFalse(P.Audio->bIsUISound));ASSERT_THAT(IsFalse(P.Audio->bIsPaused));
        ASSERT_THAT(IsNear(OtherVolume,P.Other->VolumeMultiplier,0.000001f));ASSERT_THAT(IsNear(OtherPitch,P.Other->PitchMultiplier,0.000001f));
        ASSERT_THAT(AreEqual(OtherUI,static_cast<bool>(P.Other->bIsUISound)));ASSERT_THAT(AreEqual(OtherPause,static_cast<bool>(P.Other->bIsPaused)));
        ASSERT_THAT(IsTrue(P.Audio->IsRegistered()));ASSERT_THAT(IsTrue(P.Other->IsRegistered()));
        ASSERT_THAT(AreEqual(P.Actor,P.Audio->GetOwner()));ASSERT_THAT(AreEqual(P.Actor,P.Other->GetOwner()));
    }
    void TypedParametersMergeByNameAndStayPerInstance()
    {
        FAudioComponentFixture Fixture;FProbes P;if(!LoadProbes(*TestRunner,Fixture,P))return;
        ASSERT_THAT(IsTrue(Call(*TestRunner,P.Actor,TEXT("Parameters"))));ExpectParameters(*TestRunner,*P.Audio,true,123456,0.75f);
        ASSERT_THAT(AreEqual(0,P.Other->GetInstanceParameters().Num()));
        ASSERT_THAT(IsTrue(Call(*TestRunner,P.Actor,TEXT("UpdateParameters"))));
        ExpectParameters(*TestRunner,*P.Audio,false,-123456,-0.125f);ExpectParameters(*TestRunner,*P.Other,true,42,0.5f);
        ASSERT_THAT(IsTrue(Call(*TestRunner,P.Actor,TEXT("Parameters"))));
        ExpectParameters(*TestRunner,*P.Audio,true,123456,0.75f);ExpectParameters(*TestRunner,*P.Other,true,42,0.5f);
    }
    void RoutingAssetsRoundTripExactNativeIdentitiesAndNull()
    {
        FAudioComponentFixture Fixture;FProbes P;if(!LoadProbes(*TestRunner,Fixture,P))return;
        TStrongObjectPtr<USoundWave> Sound(NewObject<USoundWave>());
        TStrongObjectPtr<USoundAttenuation> Attenuation(NewObject<USoundAttenuation>());
        const auto* OtherSound=P.Other->Sound.Get();const auto* OtherAttenuation=P.Other->AttenuationSettings.Get();
        ASSERT_THAT(IsTrue(SetObject(*TestRunner,P.Actor,TEXT("InputSound"),Sound.Get())));
        ASSERT_THAT(IsTrue(SetObject(*TestRunner,P.Actor,TEXT("InputAttenuation"),Attenuation.Get())));
        ASSERT_THAT(IsTrue(Call(*TestRunner,P.Actor,TEXT("ApplyRouting"))));
        ASSERT_THAT(IsTrue(P.Audio->Sound.Get()==Sound.Get()));ASSERT_THAT(IsTrue(P.Audio->AttenuationSettings.Get()==Attenuation.Get()));
        ASSERT_THAT(IsTrue(P.Other->Sound.Get()==OtherSound));ASSERT_THAT(IsTrue(P.Other->AttenuationSettings.Get()==OtherAttenuation));
        ASSERT_THAT(IsFalse(P.Audio->IsPlaying()));
        ASSERT_THAT(IsTrue(SetObject(*TestRunner,P.Actor,TEXT("InputSound"),nullptr)));
        ASSERT_THAT(IsTrue(SetObject(*TestRunner,P.Actor,TEXT("InputAttenuation"),nullptr)));
        ASSERT_THAT(IsTrue(Call(*TestRunner,P.Actor,TEXT("ApplyRouting"))));
        ASSERT_THAT(IsNull(P.Audio->Sound.Get()));ASSERT_THAT(IsNull(P.Audio->AttenuationSettings.Get()));ASSERT_THAT(IsTrue(P.Audio->IsRegistered()));
    }
    void NoSoundDefaultsAndFilterCallsKeepNativeSemantics()
    {
        FAudioComponentFixture Fixture;FProbes P;if(!LoadProbes(*TestRunner,Fixture,P))return;
        const float LowBefore=P.Audio->LowPassFilterFrequency,HighBefore=P.Audio->HighPassFilterFrequency;
        const bool LowEnabled=P.Audio->bEnableLowPassFilter,HighEnabled=P.Audio->bEnableHighPassFilter;
        const float VolumeBefore=P.Audio->VolumeMultiplier,PitchBefore=P.Audio->PitchMultiplier;
        ASSERT_THAT(IsTrue(Call(*TestRunner,P.Actor,TEXT("NoSoundControls"))));
        ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner,P.Actor,TEXT("PlayingAfter"),false,TEXT("Script IsPlaying query reflects no-sound native state"))));
        ASSERT_THAT(IsNull(P.Audio->Sound.Get()));ASSERT_THAT(IsFalse(P.Audio->IsPlaying()));ASSERT_THAT(IsFalse(P.Audio->IsActive()));
        ASSERT_THAT(IsTrue(P.Audio->GetPlayState()==EAudioComponentPlayState::Stopped));
        ASSERT_THAT(IsTrue(P.Audio->IsRegistered()));ASSERT_THAT(IsFalse(P.Audio->IsBeingDestroyed()));
        // UE sends these setters to ActiveSound commands and leaves component defaults intact.
        ASSERT_THAT(IsNear(LowBefore,P.Audio->LowPassFilterFrequency,0.000001f));ASSERT_THAT(IsNear(HighBefore,P.Audio->HighPassFilterFrequency,0.000001f));
        ASSERT_THAT(AreEqual(LowEnabled,static_cast<bool>(P.Audio->bEnableLowPassFilter)));ASSERT_THAT(AreEqual(HighEnabled,static_cast<bool>(P.Audio->bEnableHighPassFilter)));
        ASSERT_THAT(IsNear(VolumeBefore,P.Audio->VolumeMultiplier,0.000001f));ASSERT_THAT(IsNear(PitchBefore,P.Audio->PitchMultiplier,0.000001f));
        ASSERT_THAT(IsFalse(P.Other->IsPlaying()));ASSERT_THAT(IsNull(P.Other->Sound.Get()));
    }
};

TEST_CASE("AngelscriptBind.Game.AudioComponentControls.ScalarControlsWriteNativeStateAndKeepInstancesSeparate", "[Game][AudioComponentControls]")
{
	FBindFixture_RuntimeAudioComponentControlTests_AudioComponentControls_0 FixtureInstance;
	FixtureInstance.ScalarControlsWriteNativeStateAndKeepInstancesSeparate();
}
TEST_CASE("AngelscriptBind.Game.AudioComponentControls.TypedParametersMergeByNameAndStayPerInstance", "[Game][AudioComponentControls]")
{
	FBindFixture_RuntimeAudioComponentControlTests_AudioComponentControls_0 FixtureInstance;
	FixtureInstance.TypedParametersMergeByNameAndStayPerInstance();
}
TEST_CASE("AngelscriptBind.Game.AudioComponentControls.RoutingAssetsRoundTripExactNativeIdentitiesAndNull", "[Game][AudioComponentControls]")
{
	FBindFixture_RuntimeAudioComponentControlTests_AudioComponentControls_0 FixtureInstance;
	FixtureInstance.RoutingAssetsRoundTripExactNativeIdentitiesAndNull();
}
TEST_CASE("AngelscriptBind.Game.AudioComponentControls.NoSoundDefaultsAndFilterCallsKeepNativeSemantics", "[Game][AudioComponentControls]")
{
	FBindFixture_RuntimeAudioComponentControlTests_AudioComponentControls_0 FixtureInstance;
	FixtureInstance.NoSoundDefaultsAndFilterCallsKeepNativeSemantics();
}

}
#endif
