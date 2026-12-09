#include "AngelscriptBinds.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Pawn.h"

AS_FORCE_LINK const FAngelscriptBind Bind_UAnimInstance(
    TEXT("UAnimInstance.Queries"),
    EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        auto Animation = Binds.ExistingClassForTarget("UAnimInstance");
#if !WITH_UHT_ENGINE_BINDING
        Animation.Method("APawn TryGetPawnOwner() const", METHOD_TRIVIAL(UAnimInstance, TryGetPawnOwner));
        Animation.Method("USkeletalMeshComponent GetOwningComponent() const", METHOD_TRIVIAL(UAnimInstance, GetOwningComponent));
        Animation.Method("bool IsAnyMontagePlaying() const", METHOD_TRIVIAL(UAnimInstance, IsAnyMontagePlaying));
        Animation.Method("UAnimMontage GetCurrentActiveMontage() const", METHOD_TRIVIAL(UAnimInstance, GetCurrentActiveMontage));
        Animation.Method("bool Montage_IsPlaying(const UAnimMontage Montage) const", METHOD_TRIVIAL(UAnimInstance, Montage_IsPlaying));
        Animation.Method("bool Montage_GetIsStopped(const UAnimMontage Montage) const", METHOD_TRIVIAL(UAnimInstance, Montage_GetIsStopped));
        Animation.Method("float32 Montage_GetPosition(const UAnimMontage Montage) const", METHOD_TRIVIAL(UAnimInstance, Montage_GetPosition));
#endif
        Animation.Method("FName Montage_GetCurrentSection(const UAnimMontage Montage = nullptr) const", METHOD_TRIVIAL(UAnimInstance, Montage_GetCurrentSection));
#if !WITH_UHT_ENGINE_BINDING
        Animation.Method("bool GetCurveValueWithDefault(FName CurveName, float32 DefaultValue, float32& OutValue) const", METHOD_TRIVIAL(UAnimInstance, GetCurveValueWithDefault));
#endif
    });

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UAnimInstance() { return 1; } }
