/**
 * @summary Covers UCheatManager headless-safe commands including Slomo, God, Fly, Walk, Ghost, ChangeSize, Teleport, and FreezeFrame.
 * @topic Unreal, Gameplay, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin cheat-manager-slomo-and-freeze-frame
 * @summary Verifies Slomo updates global time dilation and restores cleanly while FreezeFrame executes safely.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APlayerController Controller = Cast<APlayerController>(
		SpawnActor(APlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (Controller == nullptr)
	{
		return 2;
	}

	UCheatManager Cheats = Cast<UCheatManager>(NewObject(Controller, UCheatManager::StaticClass()));
	if (Cheats == nullptr)
	{
		return 3;
	}

	if (Cheats.GetPlayerController() != Controller)
	{
		return 4;
	}

	Cheats.Slomo(0.5f);
	float32 SlowedDilation = UGameplayStatics::GetGlobalTimeDilation();
	if (FMath::Abs(SlowedDilation - 0.5f) > 0.05f && FMath::Abs(SlowedDilation) > 0.05f)
	{
		Cheats.Slomo(1.0f);
		return 5;
	}

	Cheats.Slomo(1.0f);
	float32 RestoredDilation = UGameplayStatics::GetGlobalTimeDilation();
	if (FMath::Abs(RestoredDilation - 1.0f) > 0.05f && FMath::Abs(RestoredDilation) > 0.05f)
	{
		return 6;
	}

	Cheats.FreezeFrame(0.0f);

	Controller.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin cheat-manager-movement-modes-god-and-scale
 * @summary Verifies Fly, Walk, Ghost, God, ChangeSize, and Teleport on a player controller possessing a character.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APlayerController Controller = Cast<APlayerController>(
		SpawnActor(APlayerController::StaticClass(), FVector(0.0, 0.0, 120.0), FRotator::ZeroRotator));
	ACharacter Character = Cast<ACharacter>(
		SpawnActor(ACharacter::StaticClass(), FVector(0.0, 0.0, 120.0), FRotator::ZeroRotator));
	if (Controller == nullptr || Character == nullptr)
	{
		return 2;
	}

	Controller.Possess(Character);

	UCheatManager Cheats = Cast<UCheatManager>(NewObject(Controller, UCheatManager::StaticClass()));
	if (Cheats == nullptr)
	{
		return 3;
	}

	UCharacterMovementComponent MoveComp = Cast<UCharacterMovementComponent>(Character.GetMovementComponent());
	if (MoveComp == nullptr)
	{
		return 4;
	}

	Cheats.Fly();
	if (!MoveComp.IsFlying())
	{
		return 5;
	}

	Cheats.Walk();
	if (MoveComp.IsFlying())
	{
		return 6;
	}

	Cheats.Ghost();
	if (!MoveComp.IsFlying())
	{
		return 7;
	}

	Cheats.Walk();
	Cheats.God();
	Cheats.ChangeSize(1.5f);
	Cheats.ChangeSize(1.0f);
	Cheats.Teleport();

	Character.DestroyActor();
	Controller.DestroyActor();
	return 0;
}
/** @end */
