#pragma once
#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Components/SceneComponent.h"
#include "RuntimeComponentMetadataValidationTestTypes.generated.h"

// Original native validation controls retained from the dormant Legacy/Shared fixture.
UCLASS(BlueprintType, Blueprintable, ClassGroup=AngelscriptTest)
class UAngelscriptVerifyClassPlainActorComponent : public UActorComponent
{
	GENERATED_BODY()
};

UCLASS(Abstract, BlueprintType, Blueprintable, ClassGroup=AngelscriptTest)
class UAngelscriptVerifyClassAbstractSceneComponent : public USceneComponent
{
	GENERATED_BODY()
};

UCLASS(BlueprintType, Blueprintable, ClassGroup=AngelscriptTest, meta=(NotAngelscriptSpawnable))
class UAngelscriptVerifyClassNotSpawnableSceneComponent : public USceneComponent
{
	GENERATED_BODY()
};
