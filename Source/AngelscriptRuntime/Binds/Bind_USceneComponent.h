#pragma once

#include "CoreMinimal.h"
#include "Engine/ScopedMovementUpdate.h"

class AActor;
class UClass;
class USceneComponent;

struct FAngelscriptUSceneComponentBinds
{
	struct FScriptScopedMovementUpdate : FScopedMovementUpdate
	{
		void* operator new(std::size_t Count, void* Pointer)
		{
			return Pointer;
		}

		void operator delete(void*)
		{
		}

		explicit FScriptScopedMovementUpdate(USceneComponent* Component)
			: FScopedMovementUpdate(Component)
		{
		}

		~FScriptScopedMovementUpdate()
		{
		}
	};

	static USceneComponent* GetChildComponentByClass(
		USceneComponent* ParentComponent,
		TSubclassOf<USceneComponent> ComponentClass);
	static void GetChildrenComponentsByClass(
		USceneComponent* ParentComponent,
		UClass* ComponentClass,
		bool bIncludeAllDescendants,
		TArray<USceneComponent*>& OutComponents,
		int TypeId);
	static FTransform GetComponentTransform(USceneComponent* Component);
	static void SetRelativeLocation(USceneComponent* Component, const FVector& NewLocation);
	static void SetRelativeRotation(USceneComponent* Component, const FRotator& NewRotation);
	static void SetRelativeRotationQuat(USceneComponent* Component, const FQuat& NewRotation);
	static void SetRelativeLocationAndRotationQuat(USceneComponent* Component, const FVector& NewLocation, const FQuat& NewRotation);
	static void AddRelativeRotationQuat(USceneComponent* Component, const FQuat& DeltaRotation);
	static void AddLocalRotationQuat(USceneComponent* Component, const FQuat& DeltaRotation);
	static void SetWorldRotationQuat(USceneComponent* Component, const FQuat& NewRotation);
	static void SetWorldLocationAndRotationQuat(USceneComponent* Component, const FVector& NewLocation, const FQuat& NewRotation);
	static void AddWorldRotationQuat(USceneComponent* Component, const FQuat& DeltaRotation);
	static bool IsAttachedToActor(const USceneComponent* Component, const AActor* CheckActor);
	static void SetComponentVelocity(USceneComponent* Component, const FVector& Velocity);

	static void ConstructScopedMovementUpdate(
		FScriptScopedMovementUpdate* Address,
		USceneComponent* Component);
	static void DestructScopedMovementUpdate(FScriptScopedMovementUpdate& Scope);
};
