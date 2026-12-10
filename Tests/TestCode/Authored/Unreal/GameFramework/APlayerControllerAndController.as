/**
 * @summary Verify AController and APlayerController headless rotation, possession, view target, input, and camera/cheat queries.
 * @topic Unreal, GameFramework, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin controller-possession-and-rotation
 * @summary Verify AController control rotation, possession, view target, line-of-sight, and player controller flags.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APlayerController Controller = Cast<APlayerController>(
		SpawnActor(APlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	APawn Pawn = Cast<APawn>(
		SpawnActor(APawn::StaticClass(), FVector(50.0, 0.0, 0.0), FRotator::ZeroRotator));
	if (Controller == nullptr || Pawn == nullptr)
	{
		return 2;
	}

	if (!Controller.IsPlayerController())
	{
		Pawn.DestroyActor();
		Controller.DestroyActor();
		return 3;
	}

	FRotator TargetRot(15.0, 45.0, 0.0);
	Controller.SetControlRotation(TargetRot);
	FRotator ReadRot = Controller.GetControlRotation();
	if (!ReadRot.Equals(TargetRot, 0.1))
	{
		Pawn.DestroyActor();
		Controller.DestroyActor();
		return 4;
	}

	Controller.Possess(Pawn);
	if (Controller.GetPawn() != Pawn)
	{
		Controller.UnPossess();
		Pawn.DestroyActor();
		Controller.DestroyActor();
		return 5;
	}

	AActor ViewTarget = Controller.GetViewTarget();
	if (ViewTarget == nullptr)
	{
		Controller.UnPossess();
		Pawn.DestroyActor();
		Controller.DestroyActor();
		return 6;
	}

	bool bLos = Controller.LineOfSightTo(Pawn, FVector::ZeroVector, false);
	if (!bLos)
	{
		Controller.UnPossess();
		Pawn.DestroyActor();
		Controller.DestroyActor();
		return 7;
	}

	Controller.UnPossess();
	if (Controller.GetPawn() != nullptr)
	{
		Pawn.DestroyActor();
		Controller.DestroyActor();
		return 8;
	}
	Pawn.DestroyActor();
	Controller.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin player-controller-headless-subset
 * @summary Verify APlayerController view target blend, rotation input, key state queries, spectator/HUD access, and camera/force-feedback calls.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APlayerController Controller = Cast<APlayerController>(
		SpawnActor(APlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	AActor TargetActor = SpawnActor(AActor::StaticClass(), FVector(200.0, 0.0, 0.0), FRotator::ZeroRotator);
	if (Controller == nullptr || TargetActor == nullptr)
	{
		return 2;
	}

	Controller.SetViewTargetWithBlend(TargetActor, 0.25f, EViewTargetBlendFunction::VTBlend_Linear, 0.0f, false);
	Controller.AddPitchInput(1.0f);
	Controller.AddYawInput(2.0f);
	Controller.AddRollInput(0.5f);

	if (Controller.IsInputKeyDown(EKeys::SpaceBar))
	{
		TargetActor.DestroyActor();
		Controller.DestroyActor();
		return 3;
	}

	AHUD Hud = Controller.GetHUD();
	ASpectatorPawn Spectator = Controller.GetSpectatorPawn();
	UCheatManager CheatMgr = Controller.CheatManager;
	if (Hud != nullptr && !IsValid(Hud))
	{
		TargetActor.DestroyActor();
		Controller.DestroyActor();
		return 4;
	}
	if (Spectator != nullptr && !IsValid(Spectator))
	{
		TargetActor.DestroyActor();
		Controller.DestroyActor();
		return 5;
	}
	if (CheatMgr != nullptr && !IsValid(CheatMgr))
	{
		TargetActor.DestroyActor();
		Controller.DestroyActor();
		return 7;
	}

	Controller.PlayDynamicForceFeedback(0.5f, 0.1f, true, true, true, true, EDynamicForceFeedbackAction::Start, FLatentActionInfo());
	Controller.PlayDynamicForceFeedback(0.0f, 0.0f, false, false, false, false, EDynamicForceFeedbackAction::Stop, FLatentActionInfo());

	TargetActor.DestroyActor();
	Controller.DestroyActor();
	return 0;
}
/** @end */
