/**
 * @summary Verify UAIPerceptionComponent, UAIPerceptionStimuliSourceComponent, UAIPerceptionSystem, UAISenseConfig, UAISense_Blueprint, and UPawnSensingComponent APIs.
 * @topic Unreal, NavigationAndAI, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin ai-perception-component-and-stimuli-source
 * @summary Verify UAIPerceptionComponent listener updates, forgetting, actor queries, sense toggling, and UAIPerceptionStimuliSourceComponent registration.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AAIController Controller = Cast<AAIController>(
		SpawnActor(AAIController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (Controller == nullptr)
	{
		return 2;
	}

	UAIPerceptionComponent PerceptionComp = Cast<UAIPerceptionComponent>(
		NewObject(Controller, UAIPerceptionComponent::StaticClass()));
	if (PerceptionComp == nullptr)
	{
		Controller.DestroyActor();
		return 3;
	}

	PerceptionComp.RequestStimuliListenerUpdate();
	PerceptionComp.SetSenseEnabled(UAISense_Sight::StaticClass(), false);
	PerceptionComp.SetSenseEnabled(UAISense_Sight::StaticClass(), true);

	TArray<AActor> HostileActors;
	PerceptionComp.GetPerceivedHostileActors(HostileActors);
	if (HostileActors.Num() != 0)
	{
		Controller.DestroyActor();
		return 4;
	}

	TArray<AActor> SightActors;
	PerceptionComp.GetCurrentlyPerceivedActors(UAISense_Sight::StaticClass(), SightActors);
	if (SightActors.Num() != 0)
	{
		Controller.DestroyActor();
		return 5;
	}

	PerceptionComp.ForgetAll();

	APawn TargetPawn = Cast<APawn>(
		SpawnActor(APawn::StaticClass(), FVector(300.0, 0.0, 0.0), FRotator::ZeroRotator));
	if (TargetPawn == nullptr)
	{
		Controller.DestroyActor();
		return 6;
	}

	UAIPerceptionStimuliSourceComponent StimuliComp = Cast<UAIPerceptionStimuliSourceComponent>(
		NewObject(TargetPawn, UAIPerceptionStimuliSourceComponent::StaticClass()));
	if (StimuliComp == nullptr)
	{
		TargetPawn.DestroyActor();
		Controller.DestroyActor();
		return 7;
	}

	StimuliComp.RegisterForSense(UAISense_Sight::StaticClass());
	StimuliComp.RegisterWithPerceptionSystem();
	StimuliComp.UnregisterFromSense(UAISense_Sight::StaticClass());
	StimuliComp.UnregisterFromPerceptionSystem();

	FAIStimulus EmptyStimulus;
	TSubclassOf<UAISense> SenseClass = UAIPerceptionSystem::GetSenseClassForStimulus(EmptyStimulus);
	if (SenseClass != nullptr && !SenseClass.Get().IsChildOf(UAISense::StaticClass()))
	{
		TargetPawn.DestroyActor();
		Controller.DestroyActor();
		return 8;
	}

	UAIPerceptionSystem::RegisterPerceptionStimuliSource(UAISense_Hearing::StaticClass(), TargetPawn);

	TargetPawn.DestroyActor();
	Controller.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin ai-sense-configs-and-blueprint-sense
 * @summary Verify UAISenseConfig_Sight and UAISenseConfig_Hearing defaults plus a UAISense_Blueprint AngelScript subclass.
 */
UCLASS()
class UCustomThermalSense : UAISense_Blueprint
{
	UPROPERTY()
	int32 RegisteredCount = 0;

	UPROPERTY()
	int32 UnregisteredCount = 0;

	UFUNCTION(BlueprintOverride)
	float32 OnUpdate(const TArray<UAISenseEvent>& EventsToProcess)
	{
		return 1.0f;
	}

	UFUNCTION(BlueprintOverride)
	void OnListenerRegistered(AActor ActorListener, UAIPerceptionComponent PerceptionComponent)
	{
		RegisteredCount += 1;
	}

	UFUNCTION(BlueprintOverride)
	void OnListenerUnregistered(AActor ActorListener, UAIPerceptionComponent PerceptionComponent)
	{
		UnregisteredCount += 1;
	}
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UAISenseConfig_Sight SightConfig = Cast<UAISenseConfig_Sight>(
		NewObject(GetTransientPackage(), UAISenseConfig_Sight::StaticClass()));
	if (SightConfig == nullptr)
	{
		return 2;
	}
	if (SightConfig.SightRadius < 0.0f || SightConfig.LoseSightRadius < 0.0f)
	{
		return 3;
	}
	if (SightConfig.PeripheralVisionAngleDegrees < 0.0f)
	{
		return 4;
	}

	UAISenseConfig_Hearing HearingConfig = Cast<UAISenseConfig_Hearing>(
		NewObject(GetTransientPackage(), UAISenseConfig_Hearing::StaticClass()));
	if (HearingConfig == nullptr)
	{
		return 5;
	}
	if (HearingConfig.HearingRange <= 0.0f)
	{
		return 6;
	}

	UCustomThermalSense CustomSense = Cast<UCustomThermalSense>(
		NewObject(GetTransientPackage(), UCustomThermalSense::StaticClass()));
	if (CustomSense == nullptr)
	{
		return 7;
	}

	TArray<AActor> ListenerActors;
	CustomSense.GetAllListenerActors(ListenerActors);
	if (ListenerActors.Num() != 0)
	{
		return 8;
	}

	TArray<UAIPerceptionComponent> ListenerComps;
	CustomSense.GetAllListenerComponents(ListenerComps);
	if (ListenerComps.Num() != 0)
	{
		return 9;
	}

	UClass SenseClass = UCustomThermalSense::StaticClass();
	if (SenseClass.FindFunctionByName(FName("OnUpdate")) == nullptr
		|| SenseClass.FindFunctionByName(FName("OnListenerRegistered")) == nullptr
		|| SenseClass.FindFunctionByName(FName("OnListenerUnregistered")) == nullptr)
	{
		return 10;
	}

	return 0;
}
/** @end */

/**
 * @begin pawn-sensing-component-configuration
 * @summary Verify UPawnSensingComponent sensing interval, updates enabled flag, and peripheral vision angle and cosine queries.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APawn SensePawn = Cast<APawn>(
		SpawnActor(APawn::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (SensePawn == nullptr)
	{
		return 2;
	}

	UPawnSensingComponent SensingComp = Cast<UPawnSensingComponent>(
		NewObject(SensePawn, UPawnSensingComponent::StaticClass()));
	if (SensingComp == nullptr)
	{
		SensePawn.DestroyActor();
		return 3;
	}

	SensingComp.SetSensingInterval(0.25f);
	SensingComp.SetSensingUpdatesEnabled(false);
	SensingComp.SetSensingUpdatesEnabled(true);

	SensingComp.SetPeripheralVisionAngle(60.0f);
	float32 Angle = SensingComp.GetPeripheralVisionAngle();
	if (FMath::Abs(Angle - 60.0f) > 0.01f)
	{
		SensePawn.DestroyActor();
		return 4;
	}

	float32 Cosine = SensingComp.GetPeripheralVisionCosine();
	if (FMath::Abs(Cosine - 0.5f) > 0.01f)
	{
		SensePawn.DestroyActor();
		return 5;
	}

	SensePawn.DestroyActor();
	return 0;
}
/** @end */
