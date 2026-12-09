#include "Bind_USceneComponent.h"

#include "AngelscriptBinds.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "FunctionLibraries/AngelscriptComponentLibrary.h"
#include "UObject/UObjectGlobals.h"
#include "UObject/UnrealType.h"

/**
 * Scene-component manual binding surface.
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                | Purpose / parameter notes                                                                                            |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | int32 USceneComponent.GetNumChildrenComponents() const;                                    | Returns the number of direct child scene components.                                                                 |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | USceneComponent USceneComponent.GetChildComponentByClass(                                  | Returns the first matching child, with the result typed to ComponentClass.                                           |
 * |     TSubclassOf<USceneComponent> ComponentClass);                                          | @param ComponentClass Required scene-component subclass.                                                             |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void USceneComponent.GetChildrenComponentsByClass(                                         | Collects matching child components into the typed output array.                                                      |
 * |     UClass ComponentClass, bool bIncludeAllDescendants, ?& OutChildren);                   | @param bIncludeAllDescendants Includes recursive descendants when true.                                              |
 * |                                                                                            | @param OutChildren Receives an array whose element type matches ComponentClass.                                      |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FTransform USceneComponent.GetComponentTransform() const;                                  | Returns the component world transform.                                                                               |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void USceneComponent.SetRelativeLocation(const FVector& NewLocation);                      | Sets location relative to the attachment parent, in Unreal units.                                                    |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void USceneComponent.SetRelativeRotation(const FRotator& NewRotation);                     | Sets rotation relative to the attachment parent, in degrees.                                                        |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void USceneComponent.SetComponentVelocity(const FVector& Velocity);                        | Sets world-space component velocity in Unreal units per second.                                                      |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FVector USceneComponent.GetComponentVelocity() const;                                      | Returns world-space component velocity in Unreal units per second.                                                   |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | void USphereComponent.SetSphereRadius(                                                     | Sets the unscaled sphere radius in Unreal units.                                                                     |
 * |     float32 InSphereRadius, bool bUpdateOverlaps = true);                                  | @param bUpdateOverlaps Recomputes overlap state immediately when true.                                               |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | struct FScopedMovementUpdate;                                                              | Declares an RAII movement-update scope.                                                                              |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 * | FScopedMovementUpdate Scope(USceneComponent Component);                                    | Defers scoped movement updates until Scope leaves its script lifetime.                                               |
 * +--------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------------------------------+
 */

AS_FORCE_LINK const FAngelscriptBind Bind_USceneComponent(
	TEXT("USceneComponent.Functions"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (Binds.IsSharedDefinitions())
		{
			auto SceneComponent = Binds.ReferenceClassForTarget("USceneComponent", USceneComponent::StaticClass());
			SceneComponent.Method("int32 GetNumChildrenComponents() const", METHOD_TRIVIAL(USceneComponent, GetNumChildrenComponents));
			SceneComponent.Method("USceneComponent GetChildComponentByClass(TSubclassOf<USceneComponent> ComponentClass)", &FAngelscriptUSceneComponentBinds::GetChildComponentByClass).DeterminesOutputType(0);
			SceneComponent.Method("void GetChildrenComponentsByClass(UClass ComponentClass, bool bIncludeAllDescendants, ?& OutChildren)", &FAngelscriptUSceneComponentBinds::GetChildrenComponentsByClass);
#if !WITH_UHT_ENGINE_BINDING
			SceneComponent.Method("FVector GetRelativeLocation() const", METHOD_TRIVIAL(USceneComponent, GetRelativeLocation));
#endif
			SceneComponent.Method("void SetComponentVelocity(const FVector& Velocity)", &FAngelscriptUSceneComponentBinds::SetComponentVelocity);
#if !WITH_UHT_ENGINE_BINDING
			SceneComponent.Method("FVector GetComponentVelocity() const", METHOD_TRIVIAL(USceneComponent, GetComponentVelocity));
#endif
			SceneComponent.Method("void SetRelativeLocation(const FVector& NewLocation)", &FAngelscriptUSceneComponentBinds::SetRelativeLocation);
#if !WITH_UHT_ENGINE_BINDING
			SceneComponent.Method("bool IsVisible() const", METHOD_TRIVIAL(USceneComponent, IsVisible));
#endif
			SceneComponent.Method("void SetVisibility(bool bNewVisibility, bool bPropagateToChildren = false)", METHODPR_TRIVIAL(void, USceneComponent, SetVisibility, (bool, bool)));
			SceneComponent.Method("void SetHiddenInGame(bool NewHidden, bool bPropagateToChildren = false)", METHODPR_TRIVIAL(void, USceneComponent, SetHiddenInGame, (bool, bool)));
			Binds.ReferenceClassForTarget("USphereComponent", USphereComponent::StaticClass()).Method("void SetSphereRadius(float32 InSphereRadius, bool bUpdateOverlaps = true)", METHOD_TRIVIAL(USphereComponent, SetSphereRadius));
			SceneComponent.Method("void SetRelativeRotation(const FRotator& NewRotation)", &FAngelscriptUSceneComponentBinds::SetRelativeRotation);
			SceneComponent.Method("void SetWorldLocation(FVector NewLocation, bool bSweep, FHitResult& SweepHitResult, bool bTeleport)", METHOD_TRIVIAL(USceneComponent, K2_SetWorldLocation));
			SceneComponent.Method("void SetWorldRotation(FRotator NewRotation, bool bSweep, FHitResult& SweepHitResult, bool bTeleport)", METHOD_TRIVIAL(USceneComponent, K2_SetWorldRotation));
#if !WITH_UHT_ENGINE_BINDING
			SceneComponent.Method("void SetWorldScale3D(FVector NewScale)", METHOD_TRIVIAL(USceneComponent, SetWorldScale3D));
#endif
			SceneComponent.Method("void SetWorldTransform(const FTransform& NewTransform, bool bSweep, FHitResult& SweepHitResult, bool bTeleport)", METHOD_TRIVIAL(USceneComponent, K2_SetWorldTransform));
			SceneComponent.Method("FVector GetWorldLocation() const", METHOD_TRIVIAL(USceneComponent, K2_GetComponentLocation));
			SceneComponent.Method("FRotator GetWorldRotation() const", METHOD_TRIVIAL(USceneComponent, K2_GetComponentRotation));
#if !WITH_UHT_ENGINE_BINDING
			SceneComponent.Method("FTransform GetComponentTransform() const", &FAngelscriptUSceneComponentBinds::GetComponentTransform);
#endif
			SceneComponent.Method("void GetChildrenComponents(bool bIncludeAllDescendants, TArray<USceneComponent>& Children) const", METHOD_TRIVIAL(USceneComponent, GetChildrenComponents));
#if !WITH_UHT_ENGINE_BINDING
			SceneComponent.Method("FName GetAttachSocketName() const", METHOD_TRIVIAL(USceneComponent, GetAttachSocketName));
			SceneComponent.Method("FVector GetSocketLocation(FName InSocketName) const", METHOD_TRIVIAL(USceneComponent, GetSocketLocation));
			SceneComponent.Method("USceneComponent GetAttachParent() const", METHOD_TRIVIAL(USceneComponent, GetAttachParent));
#endif
			SceneComponent.Method("bool AttachToComponent(USceneComponent Parent, FName SocketName, EAttachmentRule LocationRule, EAttachmentRule RotationRule, EAttachmentRule ScaleRule, bool bWeldSimulatedBodies = true)", METHOD_TRIVIAL(USceneComponent, K2_AttachToComponent));
			SceneComponent.Method("void DetachFromComponent(EDetachmentRule LocationRule = EDetachmentRule::KeepRelative, EDetachmentRule RotationRule = EDetachmentRule::KeepRelative, EDetachmentRule ScaleRule = EDetachmentRule::KeepRelative, bool bCallModify = true)", METHOD_TRIVIAL(USceneComponent, K2_DetachFromComponent));
#if !WITH_UHT_ENGINE_BINDING
			SceneComponent.Method("bool IsAttachedTo(const USceneComponent CheckComponent) const", FUNC_TRIVIAL(UAngelscriptComponentLibrary::IsAttachedTo));
#endif
			SceneComponent.Method("bool IsAttachedTo(const AActor CheckActor) const", FUNC_TRIVIAL(FAngelscriptUSceneComponentBinds::IsAttachedToActor));
			SceneComponent.Method("void SetRelativeRotation(const FQuat& NewRotation)", &FAngelscriptUSceneComponentBinds::SetRelativeRotationQuat);
			SceneComponent.Method("void SetRelativeLocationAndRotation(const FVector& NewLocation, const FQuat& NewRotation)", &FAngelscriptUSceneComponentBinds::SetRelativeLocationAndRotationQuat);
			SceneComponent.Method("void AddRelativeRotation(const FQuat& DeltaRotation)", &FAngelscriptUSceneComponentBinds::AddRelativeRotationQuat);
			SceneComponent.Method("void AddLocalRotation(const FQuat& DeltaRotation)", &FAngelscriptUSceneComponentBinds::AddLocalRotationQuat);
			SceneComponent.Method("void SetWorldRotation(const FQuat& NewRotation)", &FAngelscriptUSceneComponentBinds::SetWorldRotationQuat);
			SceneComponent.Method("void SetWorldLocationAndRotation(const FVector& NewLocation, const FQuat& NewRotation)", &FAngelscriptUSceneComponentBinds::SetWorldLocationAndRotationQuat);
			SceneComponent.Method("void AddWorldRotation(const FQuat& DeltaRotation)", &FAngelscriptUSceneComponentBinds::AddWorldRotationQuat);
			SceneComponent.Method("void SetMobility(EComponentMobility InMobility)", METHOD_TRIVIAL(USceneComponent, SetMobility));
			return;
		}
		auto USceneComponent_ = Binds.ExistingClassForTarget("USceneComponent");
#if !WITH_UHT_ENGINE_BINDING
		USceneComponent_.Method("int32 GetNumChildrenComponents() const", METHOD_TRIVIAL(USceneComponent, GetNumChildrenComponents));
#endif
		USceneComponent_.Method(
			"USceneComponent GetChildComponentByClass(TSubclassOf<USceneComponent> ComponentClass)",
			&FAngelscriptUSceneComponentBinds::GetChildComponentByClass)
			.DeterminesOutputType(0);
		USceneComponent_.Method(
			"void GetChildrenComponentsByClass(UClass ComponentClass, bool bIncludeAllDescendants, ?& OutChildren)",
			&FAngelscriptUSceneComponentBinds::GetChildrenComponentsByClass);
		USceneComponent_.Method(
			"FTransform GetComponentTransform() const",
			&FAngelscriptUSceneComponentBinds::GetComponentTransform);
		USceneComponent_.Method(
			"void SetRelativeLocation(const FVector& NewLocation)",
			&FAngelscriptUSceneComponentBinds::SetRelativeLocation);
		USceneComponent_.Method(
			"void SetRelativeRotation(const FRotator& NewRotation)",
			&FAngelscriptUSceneComponentBinds::SetRelativeRotation);
		USceneComponent_.Method(
			"void SetRelativeRotation(const FQuat& NewRotation)",
			&FAngelscriptUSceneComponentBinds::SetRelativeRotationQuat);
		USceneComponent_.Method(
			"void SetRelativeLocationAndRotation(const FVector& NewLocation, const FQuat& NewRotation)",
			&FAngelscriptUSceneComponentBinds::SetRelativeLocationAndRotationQuat);
		USceneComponent_.Method(
			"void AddRelativeRotation(const FQuat& DeltaRotation)",
			&FAngelscriptUSceneComponentBinds::AddRelativeRotationQuat);
		USceneComponent_.Method(
			"void AddLocalRotation(const FQuat& DeltaRotation)",
			&FAngelscriptUSceneComponentBinds::AddLocalRotationQuat);
		USceneComponent_.Method(
			"void SetWorldRotation(const FQuat& NewRotation)",
			&FAngelscriptUSceneComponentBinds::SetWorldRotationQuat);
		USceneComponent_.Method(
			"void SetWorldLocationAndRotation(const FVector& NewLocation, const FQuat& NewRotation)",
			&FAngelscriptUSceneComponentBinds::SetWorldLocationAndRotationQuat);
		USceneComponent_.Method(
			"void AddWorldRotation(const FQuat& DeltaRotation)",
			&FAngelscriptUSceneComponentBinds::AddWorldRotationQuat);
		USceneComponent_.Method(
			"bool IsAttachedTo(const AActor CheckActor) const",
			FUNC_TRIVIAL(FAngelscriptUSceneComponentBinds::IsAttachedToActor));
		USceneComponent_.Method(
			"void SetComponentVelocity(const FVector& Velocity)",
			&FAngelscriptUSceneComponentBinds::SetComponentVelocity);
#if !WITH_UHT_ENGINE_BINDING
		USceneComponent_.Method("FVector GetComponentVelocity() const", METHOD_TRIVIAL(USceneComponent, GetComponentVelocity));
#endif

		auto USphereComponent_ = Binds.ExistingClassForTarget("USphereComponent");
		USphereComponent_.Method(
			"void SetSphereRadius(float32 InSphereRadius, bool bUpdateOverlaps = true)",
			METHOD_TRIVIAL(USphereComponent, SetSphereRadius));

	#if WITH_EDITOR
		// The Blueprint version is deprecated; suppress its reflective duplicate so
		// the hand-written script surface remains the only registration.
		UFunction* Function = FindObject<UFunction>(
			nullptr,
			TEXT("/Script/Engine.SceneComponent:GetSocketQuaternion"));
		if (Function != nullptr)
		{
			Function->SetMetaData(TEXT("NotInAngelscript"), TEXT("true"));
		}
	#endif
	});

AS_FORCE_LINK const FAngelscriptBind Bind_USceneComponent_NativeProperties(
	TEXT("USceneComponent.NativeProperties"),
	EAngelscriptBindPhase::PostReflectionBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (!Binds.IsSharedDefinitions()) return;
		const auto* RelativeLocation = FindFProperty<FStructProperty>(USceneComponent::StaticClass(), TEXT("RelativeLocation"));
		check(RelativeLocation != nullptr);
		Binds.ExistingClassForTarget("USceneComponent").Property("const FVector RelativeLocation", static_cast<size_t>(RelativeLocation->GetOffset_ForInternal()));
		const auto* RelativeRotation = FindFProperty<FStructProperty>(USceneComponent::StaticClass(), TEXT("RelativeRotation"));
		check(RelativeRotation != nullptr);
		Binds.ExistingClassForTarget("USceneComponent").Property("const FRotator RelativeRotation", static_cast<size_t>(RelativeRotation->GetOffset_ForInternal()));
		Binds.ExistingClassForTarget("USceneComponent").Property("EComponentMobility Mobility", &USceneComponent::Mobility);
	});

AS_FORCE_LINK const FAngelscriptBind Bind_FScopedMovementUpdate_TypeInfrastructure(
	TEXT("FScopedMovementUpdate.TypeInfrastructure"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		auto FScopedMovementUpdate_ = Binds.ValueClassForTarget<FAngelscriptUSceneComponentBinds::FScriptScopedMovementUpdate>(
			"FScopedMovementUpdate",
			FBindFlags());
		FScopedMovementUpdate_.Constructor(
			"void f(USceneComponent Component)",
			&FAngelscriptUSceneComponentBinds::ConstructScopedMovementUpdate)
			.NoDiscard();
		FScopedMovementUpdate_.Destructor(
			"void f()",
			&FAngelscriptUSceneComponentBinds::DestructScopedMovementUpdate);
	}, true);

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_USceneComponent() { return 1; } }
