#include "AngelscriptBinds.h"
#include "Components/BoxComponent.h"
#include "Components/SphereComponent.h"
#include "Components/CapsuleComponent.h"

// Shape dimensions use the native unscaled values and native overlap update policy.
AS_FORCE_LINK const FAngelscriptBind Bind_UShapeComponent_NativeDimensions(
    TEXT("UShapeComponent.NativeDimensions"), EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsHostTarget())return;
        auto Box=Binds.ReferenceClassForTarget("UBoxComponent",UBoxComponent::StaticClass());
        Box.Method("void SetBoxExtent(FVector InBoxExtent, bool bUpdateOverlaps = true)",METHOD_TRIVIAL(UBoxComponent,SetBoxExtent));
        Box.Method("FVector GetUnscaledBoxExtent() const",METHOD_TRIVIAL(UBoxComponent,GetUnscaledBoxExtent));
        auto Sphere=Binds.ReferenceClassForTarget("USphereComponent",USphereComponent::StaticClass());
        Sphere.Method("float32 GetUnscaledSphereRadius() const",METHOD_TRIVIAL(USphereComponent,GetUnscaledSphereRadius));
        auto Capsule=Binds.ReferenceClassForTarget("UCapsuleComponent",UCapsuleComponent::StaticClass());
        Capsule.Method("void SetCapsuleSize(float32 InRadius, float32 InHalfHeight, bool bUpdateOverlaps = true)",METHOD_TRIVIAL(UCapsuleComponent,SetCapsuleSize));
        Capsule.Method("float32 GetUnscaledCapsuleRadius() const",METHOD_TRIVIAL(UCapsuleComponent,GetUnscaledCapsuleRadius));
        Capsule.Method("float32 GetUnscaledCapsuleHalfHeight() const",METHOD_TRIVIAL(UCapsuleComponent,GetUnscaledCapsuleHalfHeight));
    });
