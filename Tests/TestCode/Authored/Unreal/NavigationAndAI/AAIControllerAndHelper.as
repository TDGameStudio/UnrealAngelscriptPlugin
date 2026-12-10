/**
 * @summary Verify AAIController focus, blackboard, task resource, UAIBlueprintHelperLibrary, UCrowdFollowingComponent, and UAvoidanceManager APIs.
 * @topic Unreal, NavigationAndAI, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin ai-controller-focus-and-status
 * @summary Verify AAIController focal point, actor focus, focus clearing, move status, and path following component access.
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

	AActor FocusTarget = SpawnActor(AActor::StaticClass(), FVector(500.0, 250.0, 0.0), FRotator::ZeroRotator);
	if (FocusTarget == nullptr)
	{
		Controller.DestroyActor();
		return 3;
	}

	FVector DesiredFocalPoint(300.0, 400.0, 50.0);
	Controller.SetFocalPoint(DesiredFocalPoint);
	FVector ActualFocalPoint = Controller.GetFocalPoint();
	if (!ActualFocalPoint.Equals(DesiredFocalPoint, 1.0))
	{
		FocusTarget.DestroyActor();
		Controller.DestroyActor();
		return 4;
	}

	Controller.SetFocus(FocusTarget);
	if (Controller.GetFocusActor() != FocusTarget)
	{
		FocusTarget.DestroyActor();
		Controller.DestroyActor();
		return 5;
	}

	Controller.ClearFocus();
	if (Controller.GetFocusActor() != nullptr)
	{
		FocusTarget.DestroyActor();
		Controller.DestroyActor();
		return 6;
	}

	if (Controller.GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		FocusTarget.DestroyActor();
		Controller.DestroyActor();
		return 7;
	}

	UPathFollowingComponent PathFollowingComp = Controller.GetPathFollowingComponent();
	if (PathFollowingComp == nullptr)
	{
		FocusTarget.DestroyActor();
		Controller.DestroyActor();
		return 8;
	}

	Controller.ClaimTaskResource(UGameplayTaskResource::StaticClass());
	Controller.UnclaimTaskResource(UGameplayTaskResource::StaticClass());

	FocusTarget.DestroyActor();
	Controller.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin ai-controller-blackboard-and-helper-library
 * @summary Verify AAIController UseBlackboard and UAIBlueprintHelperLibrary controller, blackboard, spawn, and path queries.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APawn SpawnedPawn = UAIBlueprintHelperLibrary::SpawnAIFromClass(
		APawn::StaticClass(),
		nullptr,
		FVector(100.0, 0.0, 50.0),
		FRotator::ZeroRotator,
		true,
		nullptr);
	if (SpawnedPawn == nullptr)
	{
		return 2;
	}

	AAIController Controller = UAIBlueprintHelperLibrary::GetAIController(SpawnedPawn);
	if (Controller == nullptr)
	{
		SpawnedPawn.DestroyActor();
		return 3;
	}

	UBlackboardData BBData = Cast<UBlackboardData>(
		NewObject(GetTransientPackage(), UBlackboardData::StaticClass()));
	if (BBData == nullptr)
	{
		Controller.DestroyActor();
		SpawnedPawn.DestroyActor();
		return 4;
	}

	UBlackboardComponent OutBBComp = nullptr;
	Controller.UseBlackboard(BBData, OutBBComp);
	if (OutBBComp == nullptr)
	{
		Controller.DestroyActor();
		SpawnedPawn.DestroyActor();
		return 5;
	}

	UBlackboardComponent QueriedBB = UAIBlueprintHelperLibrary::GetBlackboard(SpawnedPawn);
	if (QueriedBB != OutBBComp)
	{
		Controller.DestroyActor();
		SpawnedPawn.DestroyActor();
		return 6;
	}

	UNavigationPath CurrentPath = UAIBlueprintHelperLibrary::GetCurrentPath(Controller);
	if (CurrentPath != nullptr && CurrentPath.IsValid())
	{
		Controller.DestroyActor();
		SpawnedPawn.DestroyActor();
		return 7;
	}

	if (!UAIBlueprintHelperLibrary::IsValidAILocation(FVector(10.0, 20.0, 30.0)))
	{
		Controller.DestroyActor();
		SpawnedPawn.DestroyActor();
		return 8;
	}
	if (!UAIBlueprintHelperLibrary::IsValidAIRotation(FRotator(0.0, 90.0, 0.0)))
	{
		Controller.DestroyActor();
		SpawnedPawn.DestroyActor();
		return 9;
	}

	Controller.DestroyActor();
	SpawnedPawn.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin crowd-following-and-avoidance-manager
 * @summary Verify UCrowdFollowingComponent steering suspension and UAvoidanceManager UID allocation and object counting.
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

	UCrowdFollowingComponent CrowdComp = Cast<UCrowdFollowingComponent>(
		NewObject(Controller, UCrowdFollowingComponent::StaticClass()));
	if (CrowdComp == nullptr)
	{
		Controller.DestroyActor();
		return 3;
	}

	CrowdComp.SuspendCrowdSteering(true);
	CrowdComp.SuspendCrowdSteering(false);

	UAvoidanceManager AvoidanceMgr = Cast<UAvoidanceManager>(
		NewObject(GetTransientPackage(), UAvoidanceManager::StaticClass()));
	if (AvoidanceMgr == nullptr)
	{
		Controller.DestroyActor();
		return 4;
	}

	if (AvoidanceMgr.GetObjectCount() != 0)
	{
		Controller.DestroyActor();
		return 5;
	}

	int32 FirstUid = AvoidanceMgr.GetNewAvoidanceUID();
	int32 SecondUid = AvoidanceMgr.GetNewAvoidanceUID();
	if (FirstUid < 0 || SecondUid < 0)
	{
		Controller.DestroyActor();
		return 6;
	}

	Controller.DestroyActor();
	return 0;
}
/** @end */
