#include "AngelscriptBinds.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundAttenuation.h"
#include "Sound/SoundBase.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UAudioComponent(
    TEXT("UAudioComponent.Functions"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Audio = Binds.ReferenceClassForTarget("UAudioComponent", UAudioComponent::StaticClass());
#if !WITH_UHT_ENGINE_BINDING
        Audio.Method("void SetVolumeMultiplier(float32 NewVolumeMultiplier)", METHOD_TRIVIAL(UAudioComponent, SetVolumeMultiplier));
        Audio.Method("void SetPitchMultiplier(float32 NewPitchMultiplier)", METHOD_TRIVIAL(UAudioComponent, SetPitchMultiplier));
        Audio.Method("void SetUISound(bool bInUISound)", METHOD_TRIVIAL(UAudioComponent, SetUISound));
        Audio.Method("void SetPaused(bool bPause)", METHOD_TRIVIAL(UAudioComponent, SetPaused));
#endif
        Audio.Method("void Play(float32 StartTime = 0.0f)", METHOD_TRIVIAL(UAudioComponent, Play));
#if !WITH_UHT_ENGINE_BINDING
        Audio.Method("void Stop()", METHOD_TRIVIAL(UAudioComponent, Stop));
        Audio.Method("bool IsPlaying() const", METHOD_TRIVIAL(UAudioComponent, IsPlaying));
        Audio.Method("void SetBoolParameter(FName InName, bool InBool)", METHOD_TRIVIAL(UAudioComponent, SetBoolParameter));
        Audio.Method("void SetFloatParameter(FName InName, float32 InFloat)", METHOD_TRIVIAL(UAudioComponent, SetFloatParameter));
        Audio.Method("void SetIntParameter(FName InName, int32 InInt)", METHOD_TRIVIAL(UAudioComponent, SetIntParameter));
#endif
        Audio.Method("void FadeIn(float32 FadeInDuration, float32 FadeVolumeLevel = 1.0f, float32 StartTime = 0.0f, EAudioFaderCurve FadeCurve = EAudioFaderCurve::Linear)", METHOD_TRIVIAL(UAudioComponent, FadeIn));
        Audio.Method("void AdjustVolume(float32 AdjustVolumeDuration, float32 AdjustVolumeLevel, EAudioFaderCurve FadeCurve = EAudioFaderCurve::Linear)", METHOD_TRIVIAL(UAudioComponent, AdjustVolume));
        Audio.Method("void FadeOut(float32 FadeOutDuration, float32 FadeVolumeLevel, EAudioFaderCurve FadeCurve = EAudioFaderCurve::Linear)", METHOD_TRIVIAL(UAudioComponent, FadeOut));
#if !WITH_UHT_ENGINE_BINDING
        Audio.Method("void SetLowPassFilterEnabled(bool InLowPassFilterEnabled)", METHOD_TRIVIAL(UAudioComponent, SetLowPassFilterEnabled));
        Audio.Method("void SetLowPassFilterFrequency(float32 InLowPassFilterFrequency)", METHOD_TRIVIAL(UAudioComponent, SetLowPassFilterFrequency));
        Audio.Method("void SetHighPassFilterEnabled(bool InHighPassFilterEnabled)", METHOD_TRIVIAL(UAudioComponent, SetHighPassFilterEnabled));
        Audio.Method("void SetHighPassFilterFrequency(float32 InHighPassFilterFrequency)", METHOD_TRIVIAL(UAudioComponent, SetHighPassFilterFrequency));
        Audio.Method("void SetSound(USoundBase NewSound)", METHOD_TRIVIAL(UAudioComponent, SetSound));
        Audio.Method("void SetAttenuationSettings(USoundAttenuation InAttenuationSettings)", METHOD_TRIVIAL(UAudioComponent, SetAttenuationSettings));
#endif
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UAudioComponent() { return 1; } }
