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
#include "UObject/Class.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

#if WITH_ANGELSCRIPT_TESTS
namespace AngelscriptAudioComponentTests
{
    struct FAudioComponentFixture
    {
        const FString Id=FGuid::NewGuid().ToString(EGuidFormats::Digits);
        const FString Root=FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir()/TEXT("AgentTemp/ue-integration/restored-audio-components")/Id);
        FAngelscriptEngine Runtime;
        TStrongObjectPtr<UGameInstance> Instance;
        UWorld* World=nullptr;
        FString Error;
        bool Load(const FString& Source,const TCHAR* Filename)
        {
            if(!IFileManager::Get().MakeDirectory(*Root,true)||!FFileHelper::SaveStringToFile(Source,*(Root/Filename)))
            {Error=TEXT("Could not write old component source");return false;}
            FAngelscriptEngineStartupRequest Request{true,true};Request.SourceRoots.Add(Root);
            Request.ScriptPackageName=TEXT("/Script/ASAudioComponents_")+Id;
            Runtime.Start(Request);Error=Runtime.GetDiagnostic();return Runtime.IsReady();
        }
        bool CreateWorld()
        {
            if(World)return true;
            if(!GEngine){Error=TEXT("Missing engine");return false;}
            Instance.Reset(NewObject<UGameInstance>(GEngine));
            AngelscriptBindTests::InitializeHeadlessStandalone(Instance, FName(*(TEXT("ASAudioComponents_")+Id)),GetTransientPackage());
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
	static UFunction* FindAudioFunction(FName FunctionName)
	{
		return UAudioComponent::StaticClass()->FindFunctionByName(FunctionName);
	}

	static FProperty* FindFunctionParameter(UFunction* Function, FName ParameterName)
	{
		return Function != nullptr ? Function->FindPropertyByName(ParameterName) : nullptr;
	}

	static bool HasObjectParameterChildOf(UFunction* Function, FName ParameterName, const UClass* ExpectedClass)
	{
		const FObjectPropertyBase* ObjectParameter = CastField<FObjectPropertyBase>(FindFunctionParameter(Function, ParameterName));
		return ObjectParameter != nullptr
			&& ObjectParameter->PropertyClass != nullptr
			&& ExpectedClass != nullptr
			&& ObjectParameter->PropertyClass->IsChildOf(ExpectedClass);
	}

	static bool HasStructParameter(UFunction* Function, FName ParameterName, const UScriptStruct* ExpectedStruct)
	{
		const FStructProperty* StructParameter = CastField<FStructProperty>(FindFunctionParameter(Function, ParameterName));
		return StructParameter != nullptr
			&& StructParameter->Struct == ExpectedStruct;
	}

	static bool HasFloatParameter(UFunction* Function, FName ParameterName)
	{
		const FNumericProperty* Parameter = CastField<FNumericProperty>(FindFunctionParameter(Function, ParameterName));
		return Parameter != nullptr && Parameter->IsFloatingPoint();
	}

	static bool HasAudioPlayStateParameter(UFunction* Function, FName ParameterName)
	{
		const FProperty* Parameter = FindFunctionParameter(Function, ParameterName);
		if (const FEnumProperty* EnumParameter = CastField<FEnumProperty>(Parameter))
		{
			return EnumParameter->GetEnum() != nullptr
				&& EnumParameter->GetEnum()->GetFName() == FName(TEXT("EAudioComponentPlayState"));
		}

		const FByteProperty* ByteParameter = CastField<FByteProperty>(Parameter);
		return ByteParameter != nullptr
			&& ByteParameter->Enum != nullptr
			&& ByteParameter->Enum->GetFName() == FName(TEXT("EAudioComponentPlayState"));
	}

struct FBindFixture_RuntimeAudioComponentTests_AudioComponents_0 : ::AngelscriptBindTest::FBindTestFixtureBase
{
	using AudioComponents = FBindFixture_RuntimeAudioComponentTests_AudioComponents_0;

	void AudioComponentDeclarationAndControls()
	{

        FAudioComponentFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageAudioComponentActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				UAudioComponent Audio;

				UPROPERTY()
				bool bAudioComponentValid = false;

				UPROPERTY()
				bool bPlaybackControlsCallable = false;

				UPROPERTY()
				bool bParameterControlsCallable = false;

				UPROPERTY()
				bool bAudioRemainsStoppedWithoutSound = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					bAudioComponentValid = Audio != nullptr;
					if (Audio == nullptr)
					{
						return;
					}

					Audio.SetVolumeMultiplier(0.25f);
					Audio.SetPitchMultiplier(1.50f);
					Audio.SetUISound(true);
					Audio.SetPaused(true);
					Audio.SetPaused(false);
					Audio.Play(0.0f);
					Audio.Stop();
					bPlaybackControlsCallable = true;

					Audio.SetBoolParameter(FName("CoverageBool"), true);
					Audio.SetFloatParameter(FName("CoverageFloat"), 0.75f);
					Audio.SetIntParameter(FName("CoverageInt"), 12);
					bParameterControlsCallable = true;

					bAudioRemainsStoppedWithoutSound = !Audio.IsPlaying();
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageAudioComponentControls.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageAudioComponentActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Audio component controls actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		FObjectProperty* AudioProperty = FindFProperty<FObjectProperty>(ScriptClass, TEXT("Audio"));
		ASSERT_THAT(IsNotNull(AudioProperty, TEXT("Audio component property should be generated")));
		if (AudioProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(AudioProperty->PropertyClass != nullptr && AudioProperty->PropertyClass->IsChildOf(UAudioComponent::StaticClass()),
			TEXT("Audio property should reference UAudioComponent")));

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Audio coverage actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("bAudioComponentValid"), true,
			TEXT("UAudioComponent DefaultComponent should be created"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("bPlaybackControlsCallable"), true,
			TEXT("Audio playback controls should be callable from AS"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("bParameterControlsCallable"), true,
			TEXT("Audio parameter controls should be callable from AS"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("bAudioRemainsStoppedWithoutSound"), true,
			TEXT("Audio component without a sound should remain stopped after Play/Stop"))));
	}

	void AudioComponentFadeAndFilterControls()
	{

        FAudioComponentFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageAudioFadeActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				UAudioComponent Audio;

				UPROPERTY()
				bool bFadeControlsCallable = false;

				UPROPERTY()
				bool bFilterControlsCallable = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (Audio == nullptr)
					{
						return;
					}

					Audio.FadeIn(0.01f, 0.5f, 0.0f);
					Audio.AdjustVolume(0.01f, 0.25f);
					Audio.FadeOut(0.01f, 0.0f);
					bFadeControlsCallable = true;

					Audio.SetLowPassFilterEnabled(true);
					Audio.SetLowPassFilterFrequency(1200.0f);
					Audio.SetHighPassFilterEnabled(true);
					Audio.SetHighPassFilterFrequency(300.0f);
					bFilterControlsCallable = true;
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageAudioFadeAndFilterControls.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageAudioFadeActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Audio fade/filter coverage actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Audio fade/filter coverage actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("bFadeControlsCallable"), true,
			TEXT("Audio fade controls should be callable from AS"))));
		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("bFilterControlsCallable"), true,
			TEXT("Audio filter controls should be callable from AS"))));
	}

	void AudioComponentRoutingAndReflectionSurface()
	{

        FAudioComponentFixture Fixture;
        const FString ScriptSource=TEXT(R"AS(
			UCLASS()
			class ACoverageAudioRoutingActor : AActor
			{
				UPROPERTY(DefaultComponent, RootComponent)
				USceneComponent Root;

				UPROPERTY(DefaultComponent, Attach=Root)
				UAudioComponent Audio;

				UPROPERTY()
				bool bRoutingSurfaceCallable = false;

				UFUNCTION(BlueprintOverride)
				void BeginPlay()
				{
					if (Audio == nullptr)
					{
						return;
					}

					Audio.SetSound(nullptr);
					Audio.SetAttenuationSettings(nullptr);
					bRoutingSurfaceCallable = true;
				}
			}
			)AS");
        const bool Started=Fixture.Load(ScriptSource,TEXT("ASCoverageAudioRoutingAndReflection.as"));
        if(!Started)TestRunner->AddError(Fixture.Error);
        UClass* ScriptClass=Started?Fixture.Runtime.FindScriptClass(TEXT("ACoverageAudioRoutingActor")):nullptr;
		ASSERT_THAT(IsNotNull(ScriptClass, TEXT("Audio routing/reflection coverage actor should compile")));
		if (ScriptClass == nullptr)
		{
			return;
		}

		const FObjectPropertyBase* SoundProperty = FindFProperty<FObjectPropertyBase>(UAudioComponent::StaticClass(), TEXT("Sound"));
		const FObjectPropertyBase* AttenuationSettingsProperty = FindFProperty<FObjectPropertyBase>(UAudioComponent::StaticClass(), TEXT("AttenuationSettings"));
		const FStructProperty* AttenuationOverridesProperty = FindFProperty<FStructProperty>(UAudioComponent::StaticClass(), TEXT("AttenuationOverrides"));
		const FSetProperty* ConcurrencySetProperty = FindFProperty<FSetProperty>(UAudioComponent::StaticClass(), TEXT("ConcurrencySet"));
		ASSERT_THAT(IsNotNull(SoundProperty, TEXT("UAudioComponent.Sound should be reflected")));
		ASSERT_THAT(IsNotNull(AttenuationSettingsProperty, TEXT("UAudioComponent.AttenuationSettings should be reflected")));
		ASSERT_THAT(IsNotNull(AttenuationOverridesProperty, TEXT("UAudioComponent.AttenuationOverrides should be reflected")));
		ASSERT_THAT(IsNotNull(ConcurrencySetProperty, TEXT("UAudioComponent.ConcurrencySet should be reflected")));
		if (SoundProperty == nullptr || AttenuationSettingsProperty == nullptr || AttenuationOverridesProperty == nullptr || ConcurrencySetProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(SoundProperty->PropertyClass != nullptr && SoundProperty->PropertyClass->IsChildOf(USoundBase::StaticClass()),
			TEXT("Sound property should reference USoundBase")));
		ASSERT_THAT(IsTrue(AttenuationSettingsProperty->PropertyClass != nullptr && AttenuationSettingsProperty->PropertyClass->IsChildOf(USoundAttenuation::StaticClass()),
			TEXT("AttenuationSettings property should reference USoundAttenuation")));
		ASSERT_THAT(IsTrue(AttenuationOverridesProperty->Struct == FSoundAttenuationSettings::StaticStruct(),
			TEXT("AttenuationOverrides property should use FSoundAttenuationSettings")));

		const FObjectPropertyBase* ConcurrencyElementProperty = CastField<FObjectPropertyBase>(ConcurrencySetProperty->ElementProp);
		ASSERT_THAT(IsNotNull(ConcurrencyElementProperty, TEXT("ConcurrencySet should have an object element property")));
		if (ConcurrencyElementProperty == nullptr)
		{
			return;
		}
		ASSERT_THAT(IsTrue(ConcurrencyElementProperty->PropertyClass != nullptr && ConcurrencyElementProperty->PropertyClass->IsChildOf(USoundConcurrency::StaticClass()),
			TEXT("ConcurrencySet element should reference USoundConcurrency")));

		UFunction* SetSoundFunction = FindAudioFunction(TEXT("SetSound"));
		UFunction* AdjustAttenuationFunction = FindAudioFunction(TEXT("AdjustAttenuation"));
		UFunction* SetSubmixSendFunction = FindAudioFunction(TEXT("SetSubmixSend"));
		UFunction* SetSourceBusSendPreEffectFunction = FindAudioFunction(TEXT("SetSourceBusSendPreEffect"));
		UFunction* SetAudioBusSendPreEffectFunction = FindAudioFunction(TEXT("SetAudioBusSendPreEffect"));
		ASSERT_THAT(IsNotNull(SetSoundFunction, TEXT("SetSound should be reflected as an audio callable")));
		ASSERT_THAT(IsNotNull(AdjustAttenuationFunction, TEXT("AdjustAttenuation should be reflected as an audio callable")));
		ASSERT_THAT(IsNotNull(SetSubmixSendFunction, TEXT("SetSubmixSend should be reflected as an audio callable")));
		ASSERT_THAT(IsNotNull(SetSourceBusSendPreEffectFunction, TEXT("SetSourceBusSendPreEffect should be reflected as an audio callable")));
		ASSERT_THAT(IsNotNull(SetAudioBusSendPreEffectFunction, TEXT("SetAudioBusSendPreEffect should be reflected as an audio callable")));
		if (SetSoundFunction == nullptr || AdjustAttenuationFunction == nullptr || SetSubmixSendFunction == nullptr || SetSourceBusSendPreEffectFunction == nullptr || SetAudioBusSendPreEffectFunction == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsTrue(HasObjectParameterChildOf(SetSoundFunction, TEXT("NewSound"), USoundBase::StaticClass()),
			TEXT("SetSound should accept USoundBase")));
		ASSERT_THAT(IsTrue(HasStructParameter(AdjustAttenuationFunction, TEXT("InAttenuationSettings"), FSoundAttenuationSettings::StaticStruct()),
			TEXT("AdjustAttenuation should accept FSoundAttenuationSettings")));
		ASSERT_THAT(IsTrue(HasObjectParameterChildOf(SetSubmixSendFunction, TEXT("Submix"), USoundSubmixBase::StaticClass()),
			TEXT("SetSubmixSend should accept USoundSubmixBase")));
		ASSERT_THAT(IsTrue(HasFloatParameter(SetSubmixSendFunction, TEXT("SendLevel")),
			TEXT("SetSubmixSend should expose a send-level float")));
		ASSERT_THAT(IsTrue(HasObjectParameterChildOf(SetSourceBusSendPreEffectFunction, TEXT("SoundSourceBus"), USoundSourceBus::StaticClass()),
			TEXT("SetSourceBusSendPreEffect should accept USoundSourceBus")));
		ASSERT_THAT(IsTrue(HasFloatParameter(SetSourceBusSendPreEffectFunction, TEXT("SourceBusSendLevel")),
			TEXT("SetSourceBusSendPreEffect should expose a send-level float")));
		ASSERT_THAT(IsTrue(HasObjectParameterChildOf(SetAudioBusSendPreEffectFunction, TEXT("AudioBus"), UAudioBus::StaticClass()),
			TEXT("SetAudioBusSendPreEffect should accept UAudioBus")));
		ASSERT_THAT(IsTrue(HasFloatParameter(SetAudioBusSendPreEffectFunction, TEXT("AudioBusSendLevel")),
			TEXT("SetAudioBusSendPreEffect should expose a send-level float")));

		const FMulticastDelegateProperty* OnAudioFinishedProperty = FindFProperty<FMulticastDelegateProperty>(UAudioComponent::StaticClass(), TEXT("OnAudioFinished"));
		const FMulticastDelegateProperty* OnAudioPlayStateChangedProperty = FindFProperty<FMulticastDelegateProperty>(UAudioComponent::StaticClass(), TEXT("OnAudioPlayStateChanged"));
		const FMulticastDelegateProperty* OnAudioPlaybackPercentProperty = FindFProperty<FMulticastDelegateProperty>(UAudioComponent::StaticClass(), TEXT("OnAudioPlaybackPercent"));
		ASSERT_THAT(IsNotNull(OnAudioFinishedProperty, TEXT("OnAudioFinished delegate should be reflected")));
		ASSERT_THAT(IsNotNull(OnAudioPlayStateChangedProperty, TEXT("OnAudioPlayStateChanged delegate should be reflected")));
		ASSERT_THAT(IsNotNull(OnAudioPlaybackPercentProperty, TEXT("OnAudioPlaybackPercent delegate should be reflected")));
		if (OnAudioFinishedProperty == nullptr || OnAudioPlayStateChangedProperty == nullptr || OnAudioPlaybackPercentProperty == nullptr)
		{
			return;
		}

		ASSERT_THAT(IsNotNull(OnAudioFinishedProperty->SignatureFunction, TEXT("OnAudioFinished should expose a signature function")));
		ASSERT_THAT(IsTrue(HasAudioPlayStateParameter(OnAudioPlayStateChangedProperty->SignatureFunction, TEXT("PlayState")),
			TEXT("OnAudioPlayStateChanged signature should expose PlayState")));
		ASSERT_THAT(IsNotNull(FindFProperty<FObjectPropertyBase>(OnAudioPlaybackPercentProperty->SignatureFunction, TEXT("PlayingSoundWave")),
			TEXT("OnAudioPlaybackPercent signature should expose PlayingSoundWave")));
		ASSERT_THAT(IsTrue(HasFloatParameter(OnAudioPlaybackPercentProperty->SignatureFunction, TEXT("PlaybackPercent")),
			TEXT("OnAudioPlaybackPercent signature should expose PlaybackPercent")));

		AActor* Actor = Fixture.Spawn(ScriptClass);
		ASSERT_THAT(IsNotNull(Actor, TEXT("Audio routing/reflection coverage actor should spawn")));
		if (Actor == nullptr)
		{
			return;
		}
		Fixture.BeginPlay();

		ASSERT_THAT(IsTrue(ExpectBoolByPath(*TestRunner, Actor, TEXT("bRoutingSurfaceCallable"), true,
			TEXT("Audio routing callable surface should be callable from AS without a sound asset"))));
	}

};

TEST_CASE("AngelscriptBind.Game.AudioComponents.AudioComponentDeclarationAndControls", "[Game][AudioComponents]")
{
	FBindFixture_RuntimeAudioComponentTests_AudioComponents_0 FixtureInstance;
	FixtureInstance.AudioComponentDeclarationAndControls();
}
TEST_CASE("AngelscriptBind.Game.AudioComponents.AudioComponentFadeAndFilterControls", "[Game][AudioComponents]")
{
	FBindFixture_RuntimeAudioComponentTests_AudioComponents_0 FixtureInstance;
	FixtureInstance.AudioComponentFadeAndFilterControls();
}
TEST_CASE("AngelscriptBind.Game.AudioComponents.AudioComponentRoutingAndReflectionSurface", "[Game][AudioComponents]")
{
	FBindFixture_RuntimeAudioComponentTests_AudioComponents_0 FixtureInstance;
	FixtureInstance.AudioComponentRoutingAndReflectionSurface();
}

}
#endif
