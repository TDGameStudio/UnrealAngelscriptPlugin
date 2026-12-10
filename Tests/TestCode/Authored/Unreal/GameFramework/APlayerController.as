/**
 * @summary APlayerController host API observes merged from Bindings leftovers.
 * @topic Unreal, GameFramework, GameTest
 */

/**
 * @begin set-control-rotation
 * @summary Verify APlayerController set control rotation behavior.
 * @topic Deferred
 */
bool ObserveSetControlRotationNominal(APlayerController Controller)
{
	if (Controller == nullptr)
	{
		throw("TS_APlayerController_MutationAndLifecycle_01 setup: required Controller is null");
	}
	FRotator Before = Controller.GetControlRotation();
	FRotator NewRotation(0.0, 90.0, 0.0);
	Controller.SetControlRotation(NewRotation);
	FRotator After = Controller.GetControlRotation();
	Controller.SetControlRotation(Before);
	return After.Equals(NewRotation, 0.01);
}
/** @end */

/**
 * @begin set-player
 * @summary Verify APlayerController set player behavior.
 * @topic Deferred
 */
bool ObserveSetPlayerNominal(APlayerController Controller)
{
	if (Controller == nullptr)
	{
		throw("TS_APlayerController_MutationAndLifecycle_01 setup: required Controller is null");
	}
	ULocalPlayer Before = Controller.GetLocalPlayer();
	UPlayer NullPlayer;
	Controller.SetPlayer(NullPlayer);
	ULocalPlayer After = Controller.GetLocalPlayer();
	if (Before != nullptr)
	{
		Controller.SetPlayer(Before);
	}
	return After == nullptr;
}
/** @end */

/**
 * @begin set-view-target-with-blend
 * @summary Verify APlayerController set view target with blend behavior.
 * @topic Deferred
 */
bool ObserveSetViewTargetWithBlendNominal(APlayerController Controller, AActor ViewTarget)
{
	if (Controller == nullptr)
	{
		throw("TS_APlayerController_MutationAndLifecycle_01 setup: required Controller is null");
	}
	if (ViewTarget == nullptr)
	{
		throw("TS_APlayerController_MutationAndLifecycle_01 setup: required ViewTarget is null");
	}
	APlayerCameraManager Manager = Controller.GetPlayerCameraManager();
	Controller.SetViewTargetWithBlend(ViewTarget);
	Controller.SetViewTargetWithBlend(ViewTarget, 0.1);
	Controller.SetViewTargetWithBlend(ViewTarget, 0.1, EViewTargetBlendFunction::VTBlend_Linear);
	Controller.SetViewTargetWithBlend(ViewTarget, 0.1, EViewTargetBlendFunction::VTBlend_Linear, 0.0);
	Controller.SetViewTargetWithBlend(ViewTarget, 0.1, EViewTargetBlendFunction::VTBlend_Linear, 0.0, false);
	Controller.SetViewTargetWithBlend(ViewTarget, 0.0, EViewTargetBlendFunction::VTBlend_Linear, 2.0, true);
	AActor NullTarget;
	Controller.SetViewTargetWithBlend(NullTarget);
	return ViewTarget.IsActorInitialized() && Controller.GetPlayerCameraManager() == Manager;
}
/** @end */

/**
 * @begin add-movement-input
 * @summary Verify APlayerController add movement input behavior.
 * @topic Deferred
 */
bool ObserveAddMovementInputNominal(APawn Pawn)
{
	if (Pawn == nullptr)
	{
		throw("TS_APlayerController_MutationAndLifecycle_01 setup: required Pawn is null");
	}
	FVector Before = Pawn.GetActorLocation();
	Pawn.AddMovementInput(FVector(1.0, 0.0, 0.0));
	Pawn.AddMovementInput(FVector(0.0, 1.0, 0.0), 0.5);
	Pawn.AddMovementInput(FVector::ZeroVector, 1.0, false);
	Pawn.AddMovementInput(FVector(1.0, 0.0, 0.0), 1.0, true);
	FVector After = Pawn.GetActorLocation();
	return After.Equals(Before) && Pawn.IsActorInitialized();
}
/** @end */

/**
 * @begin add-controller-yaw-input
 * @summary Verify APlayerController add controller yaw input behavior.
 * @topic Deferred
 */
bool ObserveAddControllerYawInputNominal(APawn Pawn)
{
	if (Pawn == nullptr)
	{
		throw("TS_APlayerController_MutationAndLifecycle_01 setup: required Pawn is null");
	}
	AController Controller = Pawn.GetController();
	if (Controller == nullptr)
	{
		throw("TS_APlayerController_MutationAndLifecycle_01 setup: required Controller is null");
	}
	FRotator Before = Controller.GetControlRotation();
	Pawn.AddControllerYawInput(1.5);
	FRotator AfterPositive = Controller.GetControlRotation();
	Pawn.AddControllerYawInput(0.0);
	FRotator AfterZero = Controller.GetControlRotation();
	Pawn.AddControllerYawInput(-1.5);
	FRotator AfterNegative = Controller.GetControlRotation();
	Controller.SetControlRotation(Before);
	return !AfterPositive.Equals(Before, 0.01) && AfterZero.Equals(AfterPositive, 0.01) && !AfterNegative.Equals(AfterPositive, 0.01);
}
/** @end */

/**
 * @begin add-controller-pitch-input
 * @summary Verify APlayerController add controller pitch input behavior.
 * @topic Deferred
 */
bool ObserveAddControllerPitchInputNominal(APawn Pawn)
{
	if (Pawn == nullptr)
	{
		throw("TS_APlayerController_MutationAndLifecycle_01 setup: required Pawn is null");
	}
	AController Controller = Pawn.GetController();
	if (Controller == nullptr)
	{
		throw("TS_APlayerController_MutationAndLifecycle_01 setup: required Controller is null");
	}
	FRotator Before = Controller.GetControlRotation();
	Pawn.AddControllerPitchInput(-0.5);
	FRotator AfterNegative = Controller.GetControlRotation();
	Pawn.AddControllerPitchInput(0.0);
	FRotator AfterZero = Controller.GetControlRotation();
	Pawn.AddControllerPitchInput(0.5);
	FRotator AfterPositive = Controller.GetControlRotation();
	Controller.SetControlRotation(Before);
	return !AfterNegative.Equals(Before, 0.01) && AfterZero.Equals(AfterNegative, 0.01) && !AfterPositive.Equals(AfterNegative, 0.01);
}
/** @end */

/**
 * @begin get-pawn
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveGetPawnNominal(APlayerController Controller, APawn Expected)
{
	if (Controller == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller is null");
	}
	TSubclassOf<APlayerController> ControllerClass = APlayerController::StaticClass();
	APlayerController Cdo = ControllerClass.GetDefaultObject();
	if (Cdo == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller CDO is null");
	}
	return Cdo.GetPawn() == nullptr && Controller.GetPawn() == Expected;
}
/** @end */

/**
 * @begin get-character
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveGetCharacterNominal(APlayerController Controller, ACharacter Expected)
{
	if (Controller == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller is null");
	}
	TSubclassOf<APlayerController> ControllerClass = APlayerController::StaticClass();
	APlayerController Cdo = ControllerClass.GetDefaultObject();
	if (Cdo == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller CDO is null");
	}
	return Cdo.GetCharacter() == nullptr && Controller.GetCharacter() == Expected;
}
/** @end */

/**
 * @begin is-local-controller
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveIsLocalControllerNominal(APlayerController Controller, bool bExpectLocal)
{
	if (Controller == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller is null");
	}
	TSubclassOf<APlayerController> ControllerClass = APlayerController::StaticClass();
	APlayerController Cdo = ControllerClass.GetDefaultObject();
	if (Cdo == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller CDO is null");
	}
	return !Cdo.IsLocalController() && Controller.IsLocalController() == bExpectLocal;
}
/** @end */

/**
 * @begin is-player-controller
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveIsPlayerControllerNominal(APlayerController Controller)
{
	if (Controller == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller is null");
	}
	TSubclassOf<AController> ControllerClass = AController::StaticClass();
	AController Cdo = ControllerClass.GetDefaultObject();
	if (Cdo == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller CDO is null");
	}
	return Controller.IsPlayerController() && !Cdo.IsPlayerController();
}
/** @end */

/**
 * @begin is-local-player-controller
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveIsLocalPlayerControllerNominal(APlayerController Controller, bool bExpectLocalPlayer)
{
	if (Controller == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller is null");
	}
	TSubclassOf<AController> ControllerClass = AController::StaticClass();
	AController Cdo = ControllerClass.GetDefaultObject();
	if (Cdo == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller CDO is null");
	}
	return !Cdo.IsLocalPlayerController() && Controller.IsLocalPlayerController() == bExpectLocalPlayer;
}
/** @end */

/**
 * @begin get-control-rotation
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveGetControlRotationNominal(APlayerController Controller, const FRotator& Expected)
{
	if (Controller == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller is null");
	}
	return Controller.GetControlRotation().Equals(Expected, 0.01);
}
/** @end */

/**
 * @begin get-local-player
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveGetLocalPlayerNominal(APlayerController Controller, ULocalPlayer Expected)
{
	if (Controller == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller is null");
	}
	TSubclassOf<APlayerController> ControllerClass = APlayerController::StaticClass();
	APlayerController Cdo = ControllerClass.GetDefaultObject();
	if (Cdo == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller CDO is null");
	}
	return Cdo.GetLocalPlayer() == nullptr && Controller.GetLocalPlayer() == Expected;
}
/** @end */

/**
 * @begin get-player-state
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveGetPlayerStateNominal(APlayerController Controller, APlayerState Expected)
{
	if (Controller == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller is null");
	}
	TSubclassOf<APlayerController> ControllerClass = APlayerController::StaticClass();
	APlayerController Cdo = ControllerClass.GetDefaultObject();
	if (Cdo == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller CDO is null");
	}
	return Cdo.GetPlayerState() == nullptr && Controller.GetPlayerState() == Expected;
}
/** @end */

/**
 * @begin get-player-camera-manager
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveGetPlayerCameraManagerNominal(APlayerController Controller, APlayerCameraManager Expected)
{
	if (Controller == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller is null");
	}
	TSubclassOf<APlayerController> ControllerClass = APlayerController::StaticClass();
	APlayerController Cdo = ControllerClass.GetDefaultObject();
	if (Cdo == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Controller CDO is null");
	}
	return Cdo.GetPlayerCameraManager() == nullptr && Controller.GetPlayerCameraManager() == Expected;
}
/** @end */

/**
 * @begin get-controller
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveGetControllerNominal(APawn Pawn, AController Expected)
{
	if (Pawn == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Pawn is null");
	}
	TSubclassOf<APawn> PawnClass = APawn::StaticClass();
	APawn Cdo = PawnClass.GetDefaultObject();
	if (Cdo == nullptr)
	{
		throw("TS_APlayerController_Queries_01 setup: required Pawn CDO is null");
	}
	return Cdo.GetController() == nullptr && Pawn.GetController() == Expected;
}
/** @end */

/**
 * @begin get-player-controller
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveGetPlayerControllerNominal(APawn Pawn, APlayerController Expected)
{
	if (Pawn == nullptr)
	{
		throw("TS_APlayerController_Queries_02 setup: required Pawn is null");
	}
	TSubclassOf<APawn> PawnClass = APawn::StaticClass();
	APawn Cdo = PawnClass.GetDefaultObject();
	if (Cdo == nullptr)
	{
		throw("TS_APlayerController_Queries_02 setup: required Pawn CDO is null");
	}
	return Cdo.GetPlayerController() == nullptr && Pawn.GetPlayerController() == Expected;
}
/** @end */

/**
 * @begin is-locally-controlled
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveIsLocallyControlledNominal(APawn Pawn, bool bExpectLocal)
{
	if (Pawn == nullptr)
	{
		throw("TS_APlayerController_Queries_02 setup: required Pawn is null");
	}
	TSubclassOf<APawn> PawnClass = APawn::StaticClass();
	APawn Cdo = PawnClass.GetDefaultObject();
	if (Cdo == nullptr)
	{
		throw("TS_APlayerController_Queries_02 setup: required Pawn CDO is null");
	}
	return !Cdo.IsLocallyControlled() && Pawn.IsLocallyControlled() == bExpectLocal;
}
/** @end */

/**
 * @begin is-player-controlled
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveIsPlayerControlledNominal(APawn Pawn, bool bExpectPlayerControlled)
{
	if (Pawn == nullptr)
	{
		throw("TS_APlayerController_Queries_02 setup: required Pawn is null");
	}
	TSubclassOf<APawn> PawnClass = APawn::StaticClass();
	APawn Cdo = PawnClass.GetDefaultObject();
	if (Cdo == nullptr)
	{
		throw("TS_APlayerController_Queries_02 setup: required Pawn CDO is null");
	}
	return !Cdo.IsPlayerControlled() && Pawn.IsPlayerControlled() == bExpectPlayerControlled;
}
/** @end */

/**
 * @begin is-bot-controlled
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveIsBotControlledNominal(APawn Pawn, bool bExpectBotControlled)
{
	if (Pawn == nullptr)
	{
		throw("TS_APlayerController_Queries_02 setup: required Pawn is null");
	}
	TSubclassOf<APawn> PawnClass = APawn::StaticClass();
	APawn Cdo = PawnClass.GetDefaultObject();
	if (Cdo == nullptr)
	{
		throw("TS_APlayerController_Queries_02 setup: required Pawn CDO is null");
	}
	return !Cdo.IsBotControlled() && Pawn.IsBotControlled() == bExpectBotControlled;
}
/** @end */

/**
 * @begin APlayerController-Queries_02-get-player-state
 * @summary borrowed.
 * @topic Deferred
 */
bool ObserveGetPlayerStateNominal(APawn Pawn, APlayerState Expected)
{
	if (Pawn == nullptr)
	{
		throw("TS_APlayerController_Queries_02 setup: required Pawn is null");
	}
	TSubclassOf<APawn> PawnClass = APawn::StaticClass();
	APawn Cdo = PawnClass.GetDefaultObject();
	if (Cdo == nullptr)
	{
		throw("TS_APlayerController_Queries_02 setup: required Pawn CDO is null");
	}
	return Cdo.GetPlayerState() == nullptr && Pawn.GetPlayerState() == Expected;
}
/** @end */
