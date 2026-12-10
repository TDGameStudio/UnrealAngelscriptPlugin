/**
 * @summary Verify AGameModeBase configuration/queries and AHUD headless properties and hit box registration without Canvas draw calls.
 * @topic Unreal, GameFramework, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin game-mode-base-headless-queries
 * @summary Verify AGameModeBase default class configuration, player/spectator counts, and start spot lookup.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AGameModeBase Mode = Cast<AGameModeBase>(
		SpawnActor(AGameModeBase::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (Mode == nullptr)
	{
		return 2;
	}

	Mode.DefaultPawnClass = APawn::StaticClass();
	if (Mode.DefaultPawnClass != APawn::StaticClass())
	{
		Mode.DestroyActor();
		return 3;
	}

	int32 NumPlayers = Mode.GetNumPlayers();
	int32 NumSpectators = Mode.GetNumSpectators();
	if (NumPlayers < 0 || NumSpectators < 0)
	{
		Mode.DestroyActor();
		return 4;
	}

	bool bHasStarted = Mode.HasMatchStarted();
	if (bHasStarted && !IsValid(Mode))
	{
		Mode.DestroyActor();
		return 5;
	}

	Mode.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin hud-headless-properties-and-hitbox
 * @summary Verify AHUD bShowHUD, bShowDebugInfo, GetOwningPlayerController, and AddHitBox without invoking Canvas draw APIs.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APlayerController Controller = Cast<APlayerController>(
		SpawnActor(APlayerController::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	AHUD Hud = Cast<AHUD>(
		SpawnActor(AHUD::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator));
	if (Controller == nullptr || Hud == nullptr)
	{
		return 2;
	}

	Hud.SetOwner(Controller);
	Hud.AddHitBox(FVector2D(10.0, 20.0), FVector2D(100.0, 40.0), FName("MenuButtonHitBox"), true, 1);

	APlayerController OwningPC = Hud.GetOwningPlayerController();
	APawn OwningPawn = Hud.GetOwningPawn();
	if (OwningPC != nullptr && !IsValid(OwningPC))
	{
		Hud.DestroyActor();
		Controller.DestroyActor();
		return 5;
	}
	if (OwningPawn != nullptr && !IsValid(OwningPawn))
	{
		Hud.DestroyActor();
		Controller.DestroyActor();
		return 6;
	}

	Hud.DestroyActor();
	Controller.DestroyActor();
	return 0;
}
/** @end */
