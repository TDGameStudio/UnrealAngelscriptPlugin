#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameFramework/Actor.h"

class AController;
class APawn;
class APlayerController;
class UInputComponent;
class ULevel;
class UWorld;
class asCScriptFunction;
struct FActorSpawnParameters;

struct ANGELSCRIPTRUNTIME_API FAngelscriptActorBinds
{
	static void GetComponentsByClass(const AActor* Actor, TArray<UActorComponent*>& OutComponents, int TypeId);
	static void GetComponentsByClassWithExplicitClass(
		const AActor* Actor,
		UClass* ComponentClass,
		TArray<UActorComponent*>& OutComponents,
		int TypeId);
	static APawn* GetInstigator(const AActor* Actor);
	static AController* GetInstigatorController(const AActor* Actor);
	static UInputComponent* GetInputComponent(const AActor* Actor);
	static void EnableInput(AActor* Actor, APlayerController* PlayerController);
	static void DisableInput(AActor* Actor, APlayerController* PlayerController);

	static UActorComponent* CreateComponent(AActor* Actor, const TSubclassOf<UActorComponent>& ComponentClass, const FName& WithName);
	static UActorComponent* GetComponent(AActor* Actor, const TSubclassOf<UActorComponent>& ComponentClass, const FName& WithName);
	static UActorComponent* GetOrCreateComponent(AActor* Actor, const TSubclassOf<UActorComponent>& ComponentClass, const FName& WithName);
	static void GetAllComponents(AActor* Actor, UClass* ComponentClass, TArray<UActorComponent*>& OutComponents);

	static UActorComponent* GetComponentFromMeta(AActor* Actor, const FName& WithName);
	static UActorComponent* GetOrCreateComponentFromMeta(AActor* Actor, const FName& WithName);
	static UActorComponent* CreateComponentFromMeta(AActor* Actor, const FName& WithName);

	static void GetComponentGeneric(AActor* Actor, const TSubclassOf<UObject>& ComponentClass, void* OutComponent, int TypeId, const FName& WithName)
	{
		*(UActorComponent**)OutComponent = GetComponent(Actor, ComponentClass.Get(), WithName);
	}

	static void GetOrCreateComponentGeneric(AActor* Actor, const TSubclassOf<UObject>& ComponentClass, void* OutComponent, int TypeId, const FName& WithName)
	{
		*(UActorComponent**)OutComponent = GetOrCreateComponent(Actor, ComponentClass.Get(), WithName);
	}

	static void CreateComponentGeneric(AActor* Actor, const TSubclassOf<UObject>& ComponentClass, void* OutComponent, int TypeId, const FName& WithName)
	{
		*(UActorComponent**)OutComponent = CreateComponent(Actor, ComponentClass.Get(), WithName);
	}

	static void GetAllComponentsGeneric(AActor* Actor, const TSubclassOf<UObject>& ComponentClass, void* OutComponentsArray, int TypeId)
	{
		GetAllComponents(Actor, ComponentClass.Get(), *(TArray<UActorComponent*>*)OutComponentsArray);
	}

	static AActor* SpawnActorFromMeta(const FVector& Location, const FRotator& Rotation, const FName& Name, ULevel* Level);
	static AActor* SpawnActorFromMetaWithParameters(const FTransform& SpawnTransform, const FActorSpawnParameters& SpawnParameters);
	static AActor* SpawnActor(const TSubclassOf<AActor>& Class, const FVector& Location, const FRotator& Rotation, const FName& Name, bool bDeferredSpawn, ULevel* Level);
	static AActor* SpawnActorWithParameters(const TSubclassOf<AActor>& Class, const FTransform& SpawnTransform, const FActorSpawnParameters& SpawnParameters);
	static AActor* SpawnPersistentActor(const TSubclassOf<AActor>& Class, const FVector& Location, const FRotator& Rotation, const FName& Name, bool bDeferredSpawn);
	static AActor* SpawnPersistentActorWithParameters(const TSubclassOf<AActor>& Class, const FTransform& SpawnTransform, const FActorSpawnParameters& SpawnParameters);
	static AActor* SpawnActorInWorld(UWorld* World, const TSubclassOf<AActor>& Class, const FTransform& SpawnTransform, const FActorSpawnParameters& SpawnParameters);
	static void FinishSpawningActor(AActor* Actor);
	static void FinishSpawningActor_Transform(AActor* Actor, const FTransform& Transform);

	static void GetAllActorsOfClass(TArray<AActor*>& OutActors, int TypeId);
	static void GetAllActorsOfClassWithExplicitClass(UClass* ActorClass, TArray<AActor*>& OutActors, int TypeId);
	static void GetAllActorsOfClassWithTag(FName Tag, TArray<AActor*>& OutActors, int TypeId);

	static void SetActorRelativeRotationQuat(AActor* Actor, const FQuat& NewRelativeRotation);
	static void SetActorRotationQuat(AActor* Actor, const FQuat& NewRotation);
	static void SetActorLocationAndRotationQuat(
		AActor* Actor,
		const FVector& NewLocation,
		const FQuat& NewRotation,
		bool bTeleport);
	static void AddActorLocalRotationQuat(AActor* Actor, const FQuat& DeltaRotation);
	static void AddActorWorldRotationQuat(AActor* Actor, const FQuat& DeltaRotation);
};
