#include "Bind_AActor.h"

#include "AngelscriptBinds.h"
#include "AngelscriptTypeBindInfoReflection.h"
#include "AngelscriptType.h"

#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "UObject/UObjectIterator.h"
#include "UObject/UnrealType.h"
#include "Binds/Bind_NativeSparseDelegate.h"

using FActorHitEventHost = AngelscriptNativeSparseDelegateBinds::TEvent<FActorHitSignature,AActor>;
using FActorBeginOverlapEventHost = AngelscriptNativeSparseDelegateBinds::TEvent<FActorBeginOverlapSignature,AActor>;
using FActorEndOverlapEventHost = AngelscriptNativeSparseDelegateBinds::TEvent<FActorEndOverlapSignature,AActor>;

AS_FORCE_LINK const FAngelscriptBind Bind_AActor_DynamicEventTypes(
    TEXT("AActor.DynamicEventTypes"), EAngelscriptBindPhase::TypeDeclarations,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        FActorHitEventHost::Declare(Binds,TEXT("FActorHitSignature"),TEXT("OnActorHit"));
        FActorBeginOverlapEventHost::Declare(Binds,TEXT("FActorBeginOverlapSignature"),TEXT("OnActorBeginOverlap"));
        FActorEndOverlapEventHost::Declare(Binds,TEXT("FActorEndOverlapSignature"),TEXT("OnActorEndOverlap"));
    });

AS_FORCE_LINK const FAngelscriptBind Bind_AActor_DynamicEvents(
    TEXT("AActor.DynamicEvents"), EAngelscriptBindPhase::ExplicitBindings,
    [](FAngelscriptBinds& Binds)
    {
        if (!Binds.IsSharedDefinitions()) return;
        FActorHitEventHost::Bind(Binds,TEXT("FActorHitSignature"));
        FActorBeginOverlapEventHost::Bind(Binds,TEXT("FActorBeginOverlapSignature"));
        FActorEndOverlapEventHost::Bind(Binds,TEXT("FActorEndOverlapSignature"));
        auto Actor=Binds.ExistingClassForTarget("AActor");
        Actor.Property("FActorHitSignature OnActorHit",&AActor::OnActorHit);
        Actor.Property("FActorBeginOverlapSignature OnActorBeginOverlap",&AActor::OnActorBeginOverlap);
        Actor.Property("FActorEndOverlapSignature OnActorEndOverlap",&AActor::OnActorEndOverlap);
    });

/**
 * AActor binding surface (manual bindings and post-reflection actor factories).
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | AngelScript usage signature                                                                      | Purpose / parameter notes                                                                    |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | bool Actor.IsActorInitialized() const;                                                           | Reports whether Unreal has completed actor initialization.                                   |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | bool Actor.HasActorBegunPlay() const;                                                            | Reports whether BeginPlay has already run.                                                   |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | bool Actor.IsHidden() const;                                                                     | Returns the actor's hidden state.                                                            |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | FVector Actor.GetActorLocation() const;                                                          | Returns the actor's world-space location.                                                    |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | FRotator Actor.GetActorRotation() const;                                                         | Returns the actor's world-space rotation.                                                    |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | void Actor.SetActorScale3D(FVector NewScale3D);                                                  | Sets the actor's world-space scale.                                                          |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | void Actor.SetActorTickInterval(float32 TickInterval);                                           | Sets the interval between actor ticks.                                                       |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | FString Actor.GetActorNameOrLabel() const;                                                       | Returns the editor label or runtime object name.                                             |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | UGameInstance Actor.GetGameInstance() const;                                                     | Returns the owning world's game instance.                                                    |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | void Actor.GetComponentsByClass(                                                                 | Appends matching components without clearing the output array.                               |
 * |     ?& OutComponents) const;                                                                     | @param OutComponents Its element type selects the component class; existing entries are      |
 * |                                                                                                  | preserved.                                                                                   |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | void Actor.GetComponentsByClass(                                                                 | Appends matching components without clearing the output array.                               |
 * |     UClass ComponentClass,                                                                       | @param ComponentClass Matches this class or subclasses; it must derive from the              |
 * |     ?& OutComponents) const;                                                                     | OutComponents element type.                                                                  |
 * |                                                                                                  | @param OutComponents Receives matches while preserving existing entries.                     |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | APawn Actor.GetInstigator() const;                                                               | Returns the pawn responsible for the actor.                                                  |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | AController Actor.GetInstigatorController() const;                                               | Returns the instigator's controller.                                                         |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | UInputComponent Actor.GetInputComponent() const;                                                 | Returns the actor's input component when available.                                          |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | void Actor.EnableInput(APlayerController PlayerController);                                      | Enables input through the supplied player controller.                                        |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | void Actor.DisableInput(APlayerController PlayerController);                                     | Disables input through the supplied player controller.                                       |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | void Actor.SetReplicates(bool bInReplicates);                                                    | Enables or disables network replication.                                                     |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | void Actor::GetAllActorsOfClass(                                                                 | Appends actors without clearing the output array.                                            |
 * |     ?& OutActors);                                                                               | @param OutActors Its element type selects the actor class; existing entries are preserved.   |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | void Actor::GetAllActorsOfClass(                                                                 | Appends actors without clearing the output array.                                            |
 * |     UClass Class,                                                                                | @param Class Matches this actor class or subclasses; it must derive from the OutActors       |
 * |     ?& OutActors);                                                                               | element type.                                                                                |
 * |                                                                                                  | @param OutActors Receives matches while preserving existing entries.                         |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | void Actor::GetAllActorsOfClassWithTag(                                                          | Appends tagged actors whose class is inferred from the output array.                         |
 * |     FName TagName,                                                                               | @param TagName Entry in AActor::Tags; this is an Actor Tag, not a GameplayTag.               |
 * |     ?& OutActors);                                                                               | @param OutActors Its element type selects the actor class; existing entries are preserved.   |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | AActor Actor::SpawnActor(                                                                        | Spawns with an explicit transform and complete spawn parameters.                            |
 * |     const TSubclassOf<AActor>& Class,                                                            | @param SpawnParameters controls owner, instigator, template, collision, naming, and deferred |
 * |     const FTransform& SpawnTransform,                                                            | construction. A null OverrideLevel uses normal dynamic/caller level resolution.              |
 * |     const FActorSpawnParameters& SpawnParameters);                                               |                                                                                              |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | AActor Actor::SpawnPersistentActor(                                                              | Spawns with explicit parameters without inheriting the caller's streaming level.             |
 * |     const TSubclassOf<AActor>& Class,                                                            | @param SpawnParameters OverrideLevel is passed through unchanged.                            |
 * |     const FTransform& SpawnTransform,                                                            |                                                                                              |
 * |     const FActorSpawnParameters& SpawnParameters);                                               |                                                                                              |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | AActor UWorld.SpawnActor(                                                                        | Spawns directly in this World using the supplied complete parameter object.                  |
 * |     const TSubclassOf<AActor>& Class,                                                            | @param SpawnParameters is passed to Unreal unchanged, including OverrideLevel.               |
 * |     const FTransform& SpawnTransform,                                                            |                                                                                              |
 * |     const FActorSpawnParameters& SpawnParameters);                                               |                                                                                              |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | AActor Actor::SpawnActor(                                                                        | Spawns an actor class in the current world.                                                  |
 * |     const TSubclassOf<AActor>& Class,                                                            | @param Class Actor subclass to spawn; a null class raises a script exception.                |
 * |     const FVector& Location = FVector::ZeroVector,                                               | @param Name Requested UObject name; NAME_None lets Unreal select the name.                   |
 * |     const FRotator& Rotation = FRotator::ZeroRotator,                                            | @param bDeferredSpawn Defers construction so properties can be assigned before               |
 * |     const FName& Name = NAME_None,                                                               | Actor::FinishSpawningActor is called.                                                        |
 * |     bool bDeferredSpawn = false,                                                                 | @param Level Explicit destination level; nullptr tries the dynamic spawn level, then the     |
 * |     ULevel Level = nullptr);                                                                     | calling actor/component level, otherwise the world's default level.                          |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | void Actor::FinishSpawningActor(                                                                 | Completes a deferred spawn using the actor's current transform.                              |
 * |     AActor Actor);                                                                               | @param Actor Deferred-spawn result to finish; nullptr is ignored, while an actor that has    |
 * |                                                                                                  | begun play raises a script exception.                                                        |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | void Actor::FinishSpawningActor(                                                                 | Completes a deferred spawn using an explicit final transform.                                |
 * |     AActor Actor,                                                                                | @param Actor Deferred-spawn result to finish; nullptr is ignored, while an actor that has    |
 * |     const FTransform& SpawnTransform);                                                           | begun play raises a script exception.                                                        |
 * |                                                                                                  | @param SpawnTransform Passed to FinishSpawning instead of the actor's current transform.     |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | AActor Actor::SpawnPersistentActor(                                                              | Spawns without inheriting the caller's streaming level.                                      |
 * |     const TSubclassOf<AActor>& Class,                                                            | @param Class Actor subclass to spawn; a null class raises a script exception.                |
 * |     const FVector& Location = FVector::ZeroVector,                                               | @param Name Requested UObject name; NAME_None lets Unreal select the name.                   |
 * |     const FRotator& Rotation = FRotator::ZeroRotator,                                            | @param bDeferredSpawn Defers construction; the caller must finish the spawn.                 |
 * |     const FName& Name = NAME_None,                                                               |                                                                                              |
 * |     bool bDeferredSpawn = false);                                                                |                                                                                              |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | <ActorType> <ActorType>::Spawn(                                                                  | Spawns the reflected actor type with a strongly typed return value.                          |
 * |     const FVector& Location = FVector::ZeroVector,                                               | @param Name Requested UObject name; NAME_None lets Unreal select the name.                   |
 * |     const FRotator& Rotation = FRotator::ZeroRotator,                                            | @param Level Uses the same explicit/dynamic/caller/default resolution as SpawnActor.         |
 * |     const FName& Name = NAME_None,                                                               |                                                                                              |
 * |     ULevel Level = nullptr);                                                                     |                                                                                              |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 * | <ActorType> <ActorType>::Spawn(                                                                  | Spawns the reflected Actor type with explicit transform and parameters.        |
 * |     const FTransform& SpawnTransform,                                                            |                                                                                              |
 * |     const FActorSpawnParameters& SpawnParameters);                                               |                                                                                              |
 * +--------------------------------------------------------------------------------------------------+----------------------------------------------------------------------------------------------+
 */
AS_FORCE_LINK const FAngelscriptBind Bind_AActor(
	TEXT("AActor.Manual"),
	EAngelscriptBindPhase::ExplicitBindings,
	[](FAngelscriptBinds& Binds)
	{
		auto AActorType = Binds.ExistingClassForTarget("AActor");

		// Reflected UFunctions are not yet imported into the immutable host graph.
		if (Binds.IsSharedDefinitions())
		{
			// Borrow the real embedded tick function. Its native struct provider owns
			// construction/destruction and deliberately supplies no copy operations.
			const auto* PrimaryTick = FindFProperty<FStructProperty>(AActor::StaticClass(), TEXT("PrimaryActorTick"));
			const auto* Interval = FindFProperty<FFloatProperty>(FActorTickFunction::StaticStruct(), TEXT("TickInterval"));
			check(PrimaryTick && PrimaryTick->Struct == FActorTickFunction::StaticStruct() && Interval);
			const auto DefaultAccess = [](const FProperty& Property)
			{
				FAngelscriptType::FBindParams Access;
				Access.bCanRead = Property.HasAnyPropertyFlags(CPF_BlueprintVisible);
				Access.bCanWrite = Access.bCanRead && !Property.HasAnyPropertyFlags(CPF_BlueprintReadOnly);
				Access.bCanEdit = Property.HasAnyPropertyFlags(CPF_Edit) && !Property.HasAnyPropertyFlags(CPF_EditConst);
				return Access;
			};
			AActorType.Property("FActorTickFunction PrimaryActorTick", static_cast<size_t>(PrimaryTick->GetOffset_ForInternal()), DefaultAccess(*PrimaryTick));
			auto TickType = Binds.ExistingClassForTarget("FActorTickFunction");
			TickType.Property("float32 TickInterval", static_cast<size_t>(Interval->GetOffset_ForInternal()), DefaultAccess(*Interval));
			AActorType.Method("void DestroyActor()", METHOD_TRIVIAL(AActor, K2_DestroyActor));
#if !WITH_UHT_ENGINE_BINDING
			AActorType.Method("void SetOwner(AActor NewOwner)", METHOD_TRIVIAL(AActor, SetOwner));
			AActorType.Method("AActor GetOwner() const", METHODPR_TRIVIAL(AActor*, AActor, GetOwner, () const));
#endif
			AActorType.Method("ENetRole GetLocalRole() const", METHOD_TRIVIAL(AActor, GetLocalRole));
			AActorType.Method("ENetRole GetRemoteRole() const", METHOD_TRIVIAL(AActor, GetRemoteRole));
#if !WITH_UHT_ENGINE_BINDING
			AActorType.Method("bool HasAuthority() const", METHOD_TRIVIAL(AActor, HasAuthority));
#endif
			AActorType.Method("void SetNetDormancy(ENetDormancy NewDormancy)", METHOD_TRIVIAL(AActor, SetNetDormancy));
#if !WITH_UHT_ENGINE_BINDING
			AActorType.Method("void FlushNetDormancy()", METHOD_TRIVIAL(AActor, FlushNetDormancy));
			AActorType.Method("void ForceNetUpdate()", METHOD_TRIVIAL(AActor, ForceNetUpdate));
			AActorType.Method("void SetNetUpdateFrequency(float32 Frequency)", METHOD_TRIVIAL(AActor, SetNetUpdateFrequency));
			AActorType.Method("float32 GetNetUpdateFrequency() const", METHOD_TRIVIAL(AActor, GetNetUpdateFrequency));
			AActorType.Method("void SetMinNetUpdateFrequency(float32 MinFrequency)", METHOD_TRIVIAL(AActor, SetMinNetUpdateFrequency));
			AActorType.Method("float32 GetMinNetUpdateFrequency() const", METHOD_TRIVIAL(AActor, GetMinNetUpdateFrequency));
			AActorType.Method("void SetNetCullDistanceSquared(float32 DistanceSq)", METHOD_TRIVIAL(AActor, SetNetCullDistanceSquared));
#endif
			AActorType.Method("float32 GetNetCullDistanceSquared() const", METHOD_TRIVIAL(AActor, GetNetCullDistanceSquared));
			AActorType.Method("UActorComponent GetComponentByClass(TSubclassOf<UActorComponent> ComponentClass) const", METHODPR_TRIVIAL(UActorComponent*, AActor, GetComponentByClass, (TSubclassOf<UActorComponent>) const)).DeterminesOutputType(0);
			AActorType.Method("TArray<UActorComponent> GetComponentsByTag(TSubclassOf<UActorComponent> ComponentClass, FName Tag) const", METHOD_TRIVIAL(AActor, GetComponentsByTag)).DeterminesOutputType(0);
			AActorType.Method("void GetActorBounds(bool bOnlyCollidingComponents, FVector& Origin, FVector& BoxExtent, bool bIncludeFromChildActors = false) const", METHOD_TRIVIAL(AActor, GetActorBounds));
#if !WITH_UHT_ENGINE_BINDING
			AActorType.Method("FVector GetActorScale3D() const", METHOD_TRIVIAL(AActor, GetActorScale3D));
			AActorType.Method("USceneComponent GetRootComponent() const", METHOD_TRIVIAL(AActor, GetRootComponent));
			AActorType.Method("bool ActorHasTag(FName Tag) const", METHOD_TRIVIAL(AActor, ActorHasTag));
			AActorType.Method("bool IsActorTickEnabled() const", METHOD_TRIVIAL(AActor, IsActorTickEnabled));
			AActorType.Method("AActor GetAttachParentActor() const", METHOD_TRIVIAL(AActor, GetAttachParentActor));
#endif

			auto StaticMeshActorType = Binds.ExistingClassForTarget("AStaticMeshActor");
#if !WITH_UHT_ENGINE_BINDING
			StaticMeshActorType.Method("UStaticMeshComponent GetStaticMeshComponent() const", METHOD_TRIVIAL(AStaticMeshActor, GetStaticMeshComponent));
#endif
			if (const auto* StaticMeshCompProp = FindFProperty<FObjectProperty>(AStaticMeshActor::StaticClass(), TEXT("StaticMeshComponent")))
			{
				StaticMeshActorType.Property("const UStaticMeshComponent StaticMeshComponent", static_cast<size_t>(StaticMeshCompProp->GetOffset_ForInternal()));
			}

			auto CharacterType = Binds.ExistingClassForTarget("ACharacter");
#if !WITH_UHT_ENGINE_BINDING
			CharacterType.Method("UCharacterMovementComponent GetCharacterMovement() const", METHODPR_TRIVIAL(UCharacterMovementComponent*, ACharacter, GetCharacterMovement, () const));
#endif
			if (const auto* CharacterMovementProp = FindFProperty<FObjectProperty>(ACharacter::StaticClass(), TEXT("CharacterMovement")))
			{
				CharacterType.Property("const UCharacterMovementComponent CharacterMovement", static_cast<size_t>(CharacterMovementProp->GetOffset_ForInternal()));
			}
		}

#if !WITH_UHT_ENGINE_BINDING
		AActorType.Method("bool IsActorInitialized() const", METHOD_TRIVIAL(AActor, IsActorInitialized));
		AActorType.Method("bool HasActorBegunPlay() const", METHOD_TRIVIAL(AActor, HasActorBegunPlay));
		AActorType.Method("bool IsHidden() const", METHOD_TRIVIAL(AActor, IsHidden));
		AActorType.Method("FVector GetActorLocation() const", METHOD_TRIVIAL(AActor, GetActorLocation));
		AActorType.Method("FRotator GetActorRotation() const", METHOD_TRIVIAL(AActor, GetActorRotation));
#endif
		AActorType.Method("void SetActorRelativeRotation(const FQuat& NewRelativeRotation)", &FAngelscriptActorBinds::SetActorRelativeRotationQuat);
#if !WITH_UHT_ENGINE_BINDING
		AActorType.Method("void SetActorRotation(const FQuat& NewRotation)", &FAngelscriptActorBinds::SetActorRotationQuat);
#endif
		AActorType.Method(
			"void SetActorLocationAndRotation(const FVector& NewLocation, const FQuat& NewRotation, bool bTeleport = false)",
			&FAngelscriptActorBinds::SetActorLocationAndRotationQuat);
		AActorType.Method("void AddActorLocalRotation(const FQuat& DeltaRotation)", &FAngelscriptActorBinds::AddActorLocalRotationQuat);
		AActorType.Method("void AddActorWorldRotation(const FQuat& DeltaRotation)", &FAngelscriptActorBinds::AddActorWorldRotationQuat);
#if !WITH_UHT_ENGINE_BINDING
		AActorType.Method("void SetActorScale3D(FVector NewScale3D)", METHOD_TRIVIAL(AActor, SetActorScale3D));
		AActorType.Method("void SetActorTickInterval(float32 TickInterval)", METHOD_TRIVIAL(AActor, SetActorTickInterval));
		AActorType.Method("FString GetActorNameOrLabel() const", METHOD_TRIVIAL(AActor, GetActorNameOrLabel));
#endif
		AActorType.Method(
			"UGameInstance GetGameInstance() const",
			METHODPR_TRIVIAL(UGameInstance*, AActor, GetGameInstance, () const));

		AActorType.Method(
			"void GetComponentsByClass(?& OutComponents) const",
			&FAngelscriptActorBinds::GetComponentsByClass);
		AActorType.Method(
			"void GetComponentsByClass(UClass ComponentClass, ?& OutComponents) const",
			&FAngelscriptActorBinds::GetComponentsByClassWithExplicitClass);
#if !WITH_UHT_ENGINE_BINDING
		AActorType.Method("APawn GetInstigator() const", &FAngelscriptActorBinds::GetInstigator);
#endif
		AActorType.Method(
			"AController GetInstigatorController() const",
			&FAngelscriptActorBinds::GetInstigatorController);
		AActorType.Method("UInputComponent GetInputComponent() const", &FAngelscriptActorBinds::GetInputComponent);
#if !WITH_UHT_ENGINE_BINDING
		AActorType.Method("void EnableInput(APlayerController PlayerController)", &FAngelscriptActorBinds::EnableInput);
		AActorType.Method("void DisableInput(APlayerController PlayerController)", &FAngelscriptActorBinds::DisableInput);
		AActorType.Method("void SetReplicates(bool bInReplicates)", &AActor::SetReplicates);
		AActorType.Method("void SetReplicateMovement(bool bInReplicateMovement)", &AActor::SetReplicateMovement);
#endif

		Binds.BindGlobalFunctionForTarget(
			"void GetAllActorsOfClass(?& OutActors)",
			&FAngelscriptActorBinds::GetAllActorsOfClass);
		Binds.BindGlobalFunctionForTarget(
			"void GetAllActorsOfClass(UClass Class, ?& OutActors)",
			&FAngelscriptActorBinds::GetAllActorsOfClassWithExplicitClass);
		Binds.BindGlobalFunctionForTarget(
			"void GetAllActorsOfClassWithTag(FName TagName, ?& OutActors)",
			&FAngelscriptActorBinds::GetAllActorsOfClassWithTag);

		Binds.BindGlobalFunctionForTarget(
			"AActor SpawnActor(const TSubclassOf<AActor>& Class, const FTransform& SpawnTransform, const FActorSpawnParameters& SpawnParameters)",
			FUNC(FAngelscriptActorBinds::SpawnActorWithParameters))
			.DeterminesOutputType(0);
		Binds.BindGlobalFunctionForTarget(
			"AActor SpawnActor(const TSubclassOf<AActor>& Class, const FVector& Location = FVector::ZeroVector, const FRotator& Rotation = FRotator::ZeroRotator, const FName& Name = NAME_None, bool bDeferredSpawn = false, ULevel Level = nullptr)",
			FUNC(FAngelscriptActorBinds::SpawnActor))
			.DeterminesOutputType(0);
		Binds.BindGlobalFunctionForTarget(
			"void FinishSpawningActor(AActor Actor)",
			FUNC(FAngelscriptActorBinds::FinishSpawningActor));
		Binds.BindGlobalFunctionForTarget(
			"void FinishSpawningActor(AActor Actor, const FTransform& SpawnTransform)",
			FUNC(FAngelscriptActorBinds::FinishSpawningActor_Transform));
		Binds.BindGlobalFunctionForTarget(
			"AActor SpawnPersistentActor(const TSubclassOf<AActor>& Class, const FTransform& SpawnTransform, const FActorSpawnParameters& SpawnParameters)",
			FUNC(FAngelscriptActorBinds::SpawnPersistentActorWithParameters))
			.DeterminesOutputType(0);
		Binds.BindGlobalFunctionForTarget(
			"AActor SpawnPersistentActor(const TSubclassOf<AActor>& Class, const FVector& Location = FVector::ZeroVector, const FRotator& Rotation = FRotator::ZeroRotator, const FName& Name = NAME_None, bool bDeferredSpawn = false)",
			FUNC(FAngelscriptActorBinds::SpawnPersistentActor))
			.DeterminesOutputType(0);

		auto WorldType = Binds.ExistingClassForTarget("UWorld");
		WorldType.Method(
			"AActor SpawnActor(const TSubclassOf<AActor>& Class, const FTransform& SpawnTransform, const FActorSpawnParameters& SpawnParameters)",
			&FAngelscriptActorBinds::SpawnActorInWorld)
			.DeterminesOutputType(0);
	});

AS_FORCE_LINK const FAngelscriptBind Bind_AActor_NativeProperties(
	TEXT("AActor.NativeProperties"),
	EAngelscriptBindPhase::PostReflectionBindings,
	[](FAngelscriptBinds& Binds)
	{
		if (!Binds.IsSharedDefinitions()) return;
		// Specialize the native FName array after its element bindings are complete.
		Binds.ExistingClassForTarget("AActor").Property("TArray<FName> Tags", &AActor::Tags);
		Binds.ExistingClassForTarget("AActor").Property("float32 NetPriority", &AActor::NetPriority);
	});

AS_FORCE_LINK const FAngelscriptBind Bind_Actors(
	TEXT("AActor.PostReflection"),
	EAngelscriptBindPhase::PostReflectionBindings,
	[](FAngelscriptBinds& Binds)
	{
        if (Binds.IsSharedDefinitions())
        {
            for (const TObjectPtr<UClass>& ClassPtr : Binds.GetTargetBindState().UObjectTypeSnapshot)
            {
                UClass* Class = ClassPtr.Get();
                if (!Class || !Class->IsChildOf(AActor::StaticClass())) continue;
                const FString ClassName = FAngelscriptType::GetBoundClassName(Class);
                FAngelscriptBinds::FNamespace Namespace(Binds, ClassName);
            Binds.BindGlobalFunctionForTarget(
                FString::Printf(TEXT("%s Spawn(const FVector& Location = FVector::ZeroVector, const FRotator& Rotation = FRotator::ZeroRotator, const FName& Name = NAME_None, ULevel Level = nullptr)"), *ClassName),
                FUNC(FAngelscriptActorBinds::SpawnActorFromMeta), Class);
            Binds.BindGlobalFunctionForTarget(
                FString::Printf(TEXT("%s Spawn(const FTransform& SpawnTransform, const FActorSpawnParameters& SpawnParameters)"), *ClassName),
                FUNC(FAngelscriptActorBinds::SpawnActorFromMetaWithParameters), Class);
            }
            return;
        }
		if (Binds.IsRecording())
		{
			const auto& Snapshot = Binds.GetRecordingStore()->GetReflectedSnapshot();
			if (!Snapshot.IsValid())
			{
				Binds.GetRecordingStore()->ReportFailure(TEXT("Actor post-reflection bindings require a captured reflected snapshot."));
				return;
			}
			for (const FAngelscriptReflectedTypeRecord& Reflected : Snapshot->GetTypes())
			{
				UClass* Class = Cast<UClass>(Reflected.NativeType);
				if (!Reflected.bEligible || !Class || !Class->IsChildOf(AActor::StaticClass())) continue;
				const FString& ClassName = Reflected.Declaration.Name;
				FAngelscriptBinds::FNamespace Namespace(Binds, ClassName);
				Binds.BindGlobalFunctionForTarget(
					FString::Printf(TEXT("%s Spawn(const FVector& Location = FVector::ZeroVector, const FRotator& Rotation = FRotator::ZeroRotator, const FName& Name = NAME_None, ULevel Level = nullptr)"), *ClassName),
					FUNC(FAngelscriptActorBinds::SpawnActorFromMeta), Class);
				Binds.BindGlobalFunctionForTarget(
					FString::Printf(TEXT("%s Spawn(const FTransform& SpawnTransform, const FActorSpawnParameters& SpawnParameters)"), *ClassName),
					FUNC(FAngelscriptActorBinds::SpawnActorFromMetaWithParameters), Class);
			}
			return;
		}
		for (UClass* Class : TObjectRange<UClass>())
		{
			if (!Class->IsChildOf(AActor::StaticClass()))
				continue;

			const TSharedPtr<FAngelscriptType> Type = FAngelscriptType::GetByClass(
				Binds.GetTargetTypeDatabase(),
				Class);
			if (!Type.IsValid())
				continue;

			const FString ClassName = Type->GetAngelscriptTypeName();
			FAngelscriptBinds::FNamespace Namespace(Binds, ClassName);
			const FString FunctionDeclaration = FString::Printf(
				TEXT("%s Spawn(const FVector& Location = FVector::ZeroVector, ")
				TEXT("const FRotator& Rotation = FRotator::ZeroRotator, const FName& Name = NAME_None, ULevel Level = nullptr)"),
				*ClassName);
			Binds.BindGlobalFunctionForTarget(
				FunctionDeclaration,
				FUNC(FAngelscriptActorBinds::SpawnActorFromMeta),
				Class);

			const FString SpawnWithParametersDeclaration = FString::Printf(
				TEXT("%s Spawn(const FTransform& SpawnTransform, const FActorSpawnParameters& SpawnParameters)"),
				*ClassName);
			Binds.BindGlobalFunctionForTarget(
				SpawnWithParametersDeclaration,
				FUNC(FAngelscriptActorBinds::SpawnActorFromMetaWithParameters),
				Class);
		}
	});

namespace UE::Angelscript::Private { int32 LinkRuntimeBind_Binds_Bind_AActor() { return 1; } }
