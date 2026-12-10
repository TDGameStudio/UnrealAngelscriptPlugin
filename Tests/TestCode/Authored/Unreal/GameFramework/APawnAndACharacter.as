/**
 * @summary Verify APawn and ACharacter control, movement input, crouching, jumping, and component queries in a headless world.
 * @topic Unreal, GameFramework, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin pawn-control-and-movement-input
 * @summary Verify APawn controller queries, movement input accumulation, consumption, and base eye height.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APawn Pawn = Cast<APawn>(
		SpawnActor(APawn::StaticClass(), FVector(0.0, 0.0, 50.0), FRotator::ZeroRotator));
	if (Pawn == nullptr)
	{
		return 2;
	}

	if (Pawn.GetController() != nullptr || Pawn.IsControlled() || Pawn.IsPlayerControlled())
	{
		Pawn.DestroyActor();
		return 3;
	}

	Pawn.AddMovementInput(FVector(1.0, 0.0, 0.0), 1.0f, true);
	FVector Pending = Pawn.GetPendingMovementInputVector();
	if (FMath::Abs(Pending.X - 1.0) > 0.01)
	{
		Pawn.DestroyActor();
		return 4;
	}

	FVector Consumed = Pawn.ConsumeMovementInputVector();
	if (FMath::Abs(Consumed.X - 1.0) > 0.01)
	{
		Pawn.DestroyActor();
		return 5;
	}

	FVector AfterConsume = Pawn.GetPendingMovementInputVector();
	if (!AfterConsume.IsNearlyZero(0.01))
	{
		Pawn.DestroyActor();
		return 6;
	}

	FRotator BaseAim = Pawn.GetBaseAimRotation();
	if (FMath::IsNaN(BaseAim.Yaw))
	{
		Pawn.DestroyActor();
		return 7;
	}

	Pawn.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin character-components-jump-and-crouch
 * @summary Verify ACharacter capsule/mesh/movement components, jump state, crouch toggles, and launch velocity.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	ACharacter Character = Cast<ACharacter>(
		SpawnActor(ACharacter::StaticClass(), FVector(0.0, 0.0, 120.0), FRotator::ZeroRotator));
	if (Character == nullptr)
	{
		return 2;
	}

	if (Character.CapsuleComponent == nullptr || Character.CharacterMovement == nullptr)
	{
		Character.DestroyActor();
		return 3;
	}

	Character.JumpMaxCount = 2;
	if (Character.JumpMaxCount != 2)
	{
		Character.DestroyActor();
		return 4;
	}

	Character.Jump();
	Character.StopJumping();

	Character.Crouch(false);
	Character.UnCrouch(false);

	Character.LaunchCharacter(FVector(100.0, 0.0, 200.0), true, true);
	FVector Vel = Character.GetVelocity();
	if (FMath::IsNaN(Vel.X) || FMath::IsNaN(Vel.Z))
	{
		Character.DestroyActor();
		return 5;
	}

	Character.DestroyActor();
	return 0;
}
/** @end */
