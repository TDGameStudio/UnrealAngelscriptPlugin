/**
 * @summary Covers UChildActorComponent lifecycle, ATriggerBase collision access, APlayerStart tags, and physics or pain volumes.
 * @topic Unreal, Gameplay, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin child-actor-component-create-switch-and-clear
 * @summary Verifies SetChildActorClass creates, switches, and clears the spawned ChildActor on a UChildActorComponent.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor ParentActor = SpawnActor(AActor::StaticClass(), FVector(0.0, 0.0, 50.0), FRotator::ZeroRotator);
	if (ParentActor == nullptr)
	{
		return 2;
	}

	UChildActorComponent ChildComp = UChildActorComponent::Create(ParentActor, FName("ChildSlot"));
	if (ChildComp == nullptr)
	{
		return 3;
	}

	ChildComp.SetChildActorClass(APlayerStart::StaticClass());
	if (ChildComp.ChildActor == nullptr)
	{
		return 5;
	}

	ChildComp.SetChildActorClass(APhysicsVolume::StaticClass());
	if (ChildComp.ChildActor == nullptr)
	{
		return 7;
	}

	UClass NullActorClass = nullptr;
	ChildComp.SetChildActorClass(NullActorClass);
	if (ChildComp.ChildActor != nullptr)
	{
		return 8;
	}

	ParentActor.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin trigger-base-and-player-start-setup
 * @summary Verifies ATriggerBox as an ATriggerBase exposes a valid CollisionComponent and APlayerStart stores PlayerStartTag.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ATriggerBox TriggerBox = Cast<ATriggerBox>(
		SpawnActor(ATriggerBox::StaticClass(), FVector(100.0, 0.0, 50.0), FRotator::ZeroRotator));
	if (TriggerBox == nullptr)
	{
		return 2;
	}

	ATriggerBase BaseTrigger = Cast<ATriggerBase>(TriggerBox);
	if (BaseTrigger == nullptr || BaseTrigger.CollisionComponent == nullptr)
	{
		return 3;
	}

	APlayerStart StartPoint = Cast<APlayerStart>(
		SpawnActor(APlayerStart::StaticClass(), FVector(200.0, 0.0, 50.0), FRotator::ZeroRotator));
	if (StartPoint == nullptr)
	{
		return 4;
	}

	StartPoint.PlayerStartTag = FName("SpawnPointAlpha");
	if (StartPoint.PlayerStartTag != FName("SpawnPointAlpha"))
	{
		return 5;
	}

	TriggerBox.DestroyActor();
	StartPoint.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin physics-volume-and-pain-causing-volume-properties
 * @summary Verifies APhysicsVolume fluid and priority settings alongside APainCausingVolume damage and interval properties.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APhysicsVolume PhysVol = Cast<APhysicsVolume>(
		SpawnActor(APhysicsVolume::StaticClass(), FVector(300.0, 0.0, 50.0), FRotator::ZeroRotator));
	APainCausingVolume PainVol = Cast<APainCausingVolume>(
		SpawnActor(APainCausingVolume::StaticClass(), FVector(400.0, 0.0, 50.0), FRotator::ZeroRotator));
	if (PhysVol == nullptr || PainVol == nullptr)
	{
		return 2;
	}

	PhysVol.TerminalVelocity = 2400.0f;
	PhysVol.Priority = 15;
	PhysVol.FluidFriction = 0.85f;

	if (FMath::Abs(PhysVol.TerminalVelocity - 2400.0f) > 0.01f)
	{
		return 3;
	}
	if (PhysVol.Priority != 15)
	{
		return 4;
	}
	if (FMath::Abs(PhysVol.FluidFriction - 0.85f) > 0.01f)
	{
		return 5;
	}

	PainVol.DamagePerSec = 25.0f;
	PainVol.PainInterval = 0.5f;

	if (FMath::Abs(PainVol.DamagePerSec - 25.0f) > 0.01f)
	{
		return 8;
	}
	if (FMath::Abs(PainVol.PainInterval - 0.5f) > 0.01f)
	{
		return 9;
	}

	PhysVol.DestroyActor();
	PainVol.DestroyActor();
	return 0;
}
/** @end */
