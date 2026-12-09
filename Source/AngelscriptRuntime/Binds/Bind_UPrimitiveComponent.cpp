#include "Components/PrimitiveComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

struct FAngelscriptUPrimitiveComponentBinds
{
	static FVector GetBoundingBoxExtents(const UPrimitiveComponent* Component);
	static FVector GetBoundsOrigin(const UPrimitiveComponent* Component);
	static FVector GetBoundsExtent(const UPrimitiveComponent* Component);
	static double GetBoundsRadius(const UPrimitiveComponent* Component);
	static bool GetSelectable(const UPrimitiveComponent* Component);
	static void SetSelectable(UPrimitiveComponent* Component, bool bSelectable);
	static void SetLightmapType(UPrimitiveComponent* Component, ELightmapType Type);
};

#include "AngelscriptBinds.h"
#include "Binds/Bind_NativeSparseDelegate.h"

using FComponentHitEventHost = AngelscriptNativeSparseDelegateBinds::TEvent<FComponentHitSignature,UPrimitiveComponent>;
using FComponentBeginOverlapEventHost = AngelscriptNativeSparseDelegateBinds::TEvent<FComponentBeginOverlapSignature,UPrimitiveComponent>;
using FComponentEndOverlapEventHost = AngelscriptNativeSparseDelegateBinds::TEvent<FComponentEndOverlapSignature,UPrimitiveComponent>;

AS_FORCE_LINK const FAngelscriptBind Bind_UPrimitiveComponent_DynamicEventTypes(
    TEXT("UPrimitiveComponent.DynamicEventTypes"), EAngelscriptBindPhase::TypeDeclarations, [](FAngelscriptBinds& Binds)
    {
        if(!Binds.IsSharedDefinitions())return;
        FComponentHitEventHost::Declare(Binds,TEXT("FComponentHitSignature"),TEXT("OnComponentHit"));
        FComponentBeginOverlapEventHost::Declare(Binds,TEXT("FComponentBeginOverlapSignature"),TEXT("OnComponentBeginOverlap"));
        FComponentEndOverlapEventHost::Declare(Binds,TEXT("FComponentEndOverlapSignature"),TEXT("OnComponentEndOverlap"));
    });

/**
 * UPrimitiveComponent manual binding surface.
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                | Purpose / parameter notes                                                                                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FVector UPrimitiveComponent.GetBoundingBoxExtents() const;                                 | Returns the full axis-aligned bounding-box size.                                                                     |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FVector UPrimitiveComponent.GetBoundsOrigin() const;                                       | Returns the world-space bounds origin.                                                                               |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FVector UPrimitiveComponent.GetBoundsExtent() const;                                       | Returns the world-space box extent.                                                                                  |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | float64 UPrimitiveComponent.GetBoundsRadius() const;                                       | Returns the world-space bounds sphere radius.                                                                        |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | bool UPrimitiveComponent.GetbSelectable() const;                                           | Returns whether the component is editor-selectable.                                                                  |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void UPrimitiveComponent.SetbSelectable(bool bSelectable);                                 | Sets whether the component is editor-selectable.                                                                     |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void UPrimitiveComponent.SetLightmapType(ELightmapType Type);                              | Sets the component lightmap interaction mode.                                                                        |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 */

AS_FORCE_LINK const FAngelscriptBind Bind_UPrimitiveComponent(
	TEXT("UPrimitiveComponent"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
        if (Binds.IsSharedDefinitions())
        {
            auto Component=Binds.ReferenceClassForTarget("UPrimitiveComponent",UPrimitiveComponent::StaticClass());
#if !WITH_UHT_ENGINE_BINDING
            Component.Method("int32 GetNumMaterials() const", METHOD_TRIVIAL(UPrimitiveComponent, GetNumMaterials));
            Component.Method("UMaterialInterface GetMaterial(int32 ElementIndex) const", METHOD_TRIVIAL(UPrimitiveComponent, GetMaterial));
            Component.Method("void SetMaterial(int32 ElementIndex, UMaterialInterface Material)", METHOD_TRIVIAL(UPrimitiveComponent, SetMaterial));
#endif
            Component.Method("UMaterialInstanceDynamic CreateDynamicMaterialInstance(int32 ElementIndex, UMaterialInterface SourceMaterial = nullptr, FName OptionalName = NAME_None)", METHOD_TRIVIAL(UPrimitiveComponent, CreateDynamicMaterialInstance));
#if !WITH_UHT_ENGINE_BINDING
            Component.Method("void SetCastShadow(bool NewCastShadow)", METHOD_TRIVIAL(UPrimitiveComponent, SetCastShadow));
            Component.Method("void SetRenderCustomDepth(bool bValue)", METHOD_TRIVIAL(UPrimitiveComponent, SetRenderCustomDepth));
            Component.Method("void SetCustomDepthStencilValue(int32 Value)", METHOD_TRIVIAL(UPrimitiveComponent, SetCustomDepthStencilValue));
#endif
            Component.Method("void SetCollisionEnabled(ECollisionEnabled NewType)", METHOD_TRIVIAL(UPrimitiveComponent, SetCollisionEnabled));
            Component.Method("ECollisionEnabled GetCollisionEnabled() const", METHOD_TRIVIAL(UPrimitiveComponent, GetCollisionEnabled));
            Component.Method("void SetCollisionProfileName(FName InCollisionProfileName, bool bUpdateOverlaps = true)", METHOD_TRIVIAL(UPrimitiveComponent, SetCollisionProfileName));
#if !WITH_UHT_ENGINE_BINDING
            Component.Method("FName GetCollisionProfileName() const", METHOD_TRIVIAL(UPrimitiveComponent, GetCollisionProfileName));
            Component.Method("void SetGenerateOverlapEvents(bool bInGenerateOverlapEvents)", METHOD_TRIVIAL(UPrimitiveComponent, SetGenerateOverlapEvents));
            Component.Method("bool GetGenerateOverlapEvents() const", METHOD_TRIVIAL(UPrimitiveComponent, GetGenerateOverlapEvents));
            Component.Method("void SetNotifyRigidBodyCollision(bool bNewNotifyRigidBodyCollision)", METHOD_TRIVIAL(UPrimitiveComponent, SetNotifyRigidBodyCollision));
#endif
            Component.Method("void SetCollisionObjectType(ECollisionChannel Channel)", METHOD_TRIVIAL(UPrimitiveComponent, SetCollisionObjectType));
            Component.Method("ECollisionChannel GetCollisionObjectType() const", METHOD_TRIVIAL(UPrimitiveComponent, GetCollisionObjectType));
            Component.Method("void SetCollisionResponseToChannel(ECollisionChannel Channel, ECollisionResponse NewResponse)", METHOD_TRIVIAL(UPrimitiveComponent, SetCollisionResponseToChannel));
            Component.Method("ECollisionResponse GetCollisionResponseToChannel(ECollisionChannel Channel) const", METHOD_TRIVIAL(UPrimitiveComponent, GetCollisionResponseToChannel));
            Component.Method("void SetCollisionResponseToAllChannels(ECollisionResponse NewResponse)", METHOD_TRIVIAL(UPrimitiveComponent, SetCollisionResponseToAllChannels));
#if !WITH_UHT_ENGINE_BINDING
            Component.Method("void SetSimulatePhysics(bool bSimulate)", METHOD_TRIVIAL(UPrimitiveComponent, SetSimulatePhysics));
#endif
            Component.Method("bool IsSimulatingPhysics(FName BoneName = NAME_None) const", METHOD_TRIVIAL(UPrimitiveComponent, IsSimulatingPhysics));
#if !WITH_UHT_ENGINE_BINDING
            Component.Method("void SetEnableGravity(bool bGravityEnabled)", METHOD_TRIVIAL(UPrimitiveComponent, SetEnableGravity));
            Component.Method("bool IsGravityEnabled() const", METHOD_TRIVIAL(UPrimitiveComponent, IsGravityEnabled));
#endif
            Component.Method("void AddImpulse(FVector Impulse, FName BoneName = NAME_None, bool bVelChange = false)", METHOD_TRIVIAL(UPrimitiveComponent, AddImpulse));
            Component.Method("void AddForce(FVector Force, FName BoneName = NAME_None, bool bAccelChange = false)", METHOD_TRIVIAL(UPrimitiveComponent, AddForce));
            Component.Method("void AddTorqueInDegrees(FVector Torque, FName BoneName = NAME_None, bool bAccelChange = false)", METHOD_TRIVIAL(UPrimitiveComponent, AddTorqueInDegrees));
            Component.Method("void AddAngularImpulseInDegrees(FVector Impulse, FName BoneName = NAME_None, bool bVelChange = false)", METHOD_TRIVIAL(UPrimitiveComponent, AddAngularImpulseInDegrees));
            Component.Method("void AddRadialForce(FVector Origin, float32 Radius, float32 Strength, ERadialImpulseFalloff Falloff, bool bAccelChange = false)", METHOD_TRIVIAL(UPrimitiveComponent, AddRadialForce));
            Component.Method("void AddRadialImpulse(FVector Origin, float32 Radius, float32 Strength, ERadialImpulseFalloff Falloff, bool bVelChange = false)", METHOD_TRIVIAL(UPrimitiveComponent, AddRadialImpulse));
#if !WITH_UHT_ENGINE_BINDING
            Component.Method("void SetLinearDamping(float32 InDamping)", METHOD_TRIVIAL(UPrimitiveComponent, SetLinearDamping));
            Component.Method("float32 GetLinearDamping() const", METHOD_TRIVIAL(UPrimitiveComponent, GetLinearDamping));
            Component.Method("void SetAngularDamping(float32 InDamping)", METHOD_TRIVIAL(UPrimitiveComponent, SetAngularDamping));
            Component.Method("float32 GetAngularDamping() const", METHOD_TRIVIAL(UPrimitiveComponent, GetAngularDamping));
#endif
            Component.Method("void SetCenterOfMass(FVector CenterOfMassOffset, FName BoneName = NAME_None)", METHOD_TRIVIAL(UPrimitiveComponent, SetCenterOfMass));
            Component.Method("void SetMassOverrideInKg(FName BoneName, float32 MassInKg, bool bOverrideMass = true)", METHOD_TRIVIAL(UPrimitiveComponent, SetMassOverrideInKg));
#if !WITH_UHT_ENGINE_BINDING
            Component.Method("float32 GetMass() const", METHOD_TRIVIAL(UPrimitiveComponent, GetMass));
#endif
            Component.Method("void SetPhysicsLinearVelocity(FVector NewVel, bool bAddToCurrent = false, FName BoneName = NAME_None)", METHOD_TRIVIAL(UPrimitiveComponent, SetPhysicsLinearVelocity));
            Component.Method("FVector GetPhysicsLinearVelocity(FName BoneName = NAME_None) const", METHOD_TRIVIAL(UPrimitiveComponent, GetPhysicsLinearVelocity));
            Component.Method("void SetPhysicsAngularVelocityInDegrees(FVector NewAngVel, bool bAddToCurrent = false, FName BoneName = NAME_None)", METHOD_TRIVIAL(UPrimitiveComponent, SetPhysicsAngularVelocityInDegrees));
            Component.Method("FVector GetPhysicsAngularVelocityInDegrees(FName BoneName = NAME_None) const", METHOD_TRIVIAL(UPrimitiveComponent, GetPhysicsAngularVelocityInDegrees));
            FComponentHitEventHost::Bind(Binds,TEXT("FComponentHitSignature"));
            FComponentBeginOverlapEventHost::Bind(Binds,TEXT("FComponentBeginOverlapSignature"));
            FComponentEndOverlapEventHost::Bind(Binds,TEXT("FComponentEndOverlapSignature"));
            Component.Property("FComponentHitSignature OnComponentHit",&UPrimitiveComponent::OnComponentHit);
            Component.Property("FComponentBeginOverlapSignature OnComponentBeginOverlap",&UPrimitiveComponent::OnComponentBeginOverlap);
            Component.Property("FComponentEndOverlapSignature OnComponentEndOverlap",&UPrimitiveComponent::OnComponentEndOverlap);
        }
		auto PrimitiveComponent_ = Binds.ExistingClassForTarget("UPrimitiveComponent");
		PrimitiveComponent_.Method("FVector GetBoundingBoxExtents() const", &FAngelscriptUPrimitiveComponentBinds::GetBoundingBoxExtents);
		PrimitiveComponent_.Method("FVector GetBoundsOrigin() const", &FAngelscriptUPrimitiveComponentBinds::GetBoundsOrigin);
		PrimitiveComponent_.Method("FVector GetBoundsExtent() const", &FAngelscriptUPrimitiveComponentBinds::GetBoundsExtent);
		PrimitiveComponent_.Method("float64 GetBoundsRadius() const", &FAngelscriptUPrimitiveComponentBinds::GetBoundsRadius);
		PrimitiveComponent_.Method("bool GetbSelectable() const", &FAngelscriptUPrimitiveComponentBinds::GetSelectable);
		PrimitiveComponent_.Method("void SetbSelectable(bool bSelectable)", &FAngelscriptUPrimitiveComponentBinds::SetSelectable);
		PrimitiveComponent_.Method("void SetLightmapType(ELightmapType Type)", &FAngelscriptUPrimitiveComponentBinds::SetLightmapType);
	});

FVector FAngelscriptUPrimitiveComponentBinds::GetBoundingBoxExtents(const UPrimitiveComponent* Component)
{
	return Component->GetCollisionShape().GetExtent();
}

FVector FAngelscriptUPrimitiveComponentBinds::GetBoundsOrigin(const UPrimitiveComponent* Component)
{
	return Component->Bounds.Origin;
}

FVector FAngelscriptUPrimitiveComponentBinds::GetBoundsExtent(const UPrimitiveComponent* Component)
{
	return Component->Bounds.BoxExtent;
}

double FAngelscriptUPrimitiveComponentBinds::GetBoundsRadius(const UPrimitiveComponent* Component)
{
	return Component->Bounds.SphereRadius;
}

bool FAngelscriptUPrimitiveComponentBinds::GetSelectable(const UPrimitiveComponent* Component)
{
	return Component->bSelectable;
}

void FAngelscriptUPrimitiveComponentBinds::SetSelectable(UPrimitiveComponent* Component, bool bSelectable)
{
	Component->bSelectable = bSelectable;
}

void FAngelscriptUPrimitiveComponentBinds::SetLightmapType(UPrimitiveComponent* Component, ELightmapType Type)
{
	Component->SetLightmapType(Type);
}

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_UPrimitiveComponent() { return 1; } }
