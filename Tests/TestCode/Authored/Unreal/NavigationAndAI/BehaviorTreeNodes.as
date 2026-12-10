/**
 * @summary Verify AngelScript subclasses of UBTDecorator_BlueprintBase, UBTTask_BlueprintBase, and UBTService_BlueprintBase.
 * @topic Unreal, NavigationAndAI, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin bt-decorator-blueprint-base-subclass
 * @summary Verify subclassing UBTDecorator_BlueprintBase with BlueprintOverride condition checks, lifecycle hooks, and active state queries.
 */
UCLASS()
class UCustomThresholdBTDecorator : UBTDecorator_BlueprintBase
{
	UPROPERTY()
	bool bAllowExecution = true;

	UPROPERTY()
	int32 StartCount = 0;

	UPROPERTY()
	int32 FinishCount = 0;

	UFUNCTION(BlueprintOverride)
	bool PerformConditionCheckAI(AAIController OwnerController, APawn ControlledPawn)
	{
		return bAllowExecution && OwnerController != nullptr;
	}

	UFUNCTION(BlueprintOverride)
	bool PerformConditionCheck(AActor OwnerActor)
	{
		return bAllowExecution && OwnerActor != nullptr;
	}
}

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

	UCustomThresholdBTDecorator Decorator = Cast<UCustomThresholdBTDecorator>(
		NewObject(GetTransientPackage(), UCustomThresholdBTDecorator::StaticClass()));
	if (Decorator == nullptr)
	{
		Controller.DestroyActor();
		return 3;
	}

	if (Decorator.IsDecoratorExecutionActive())
	{
		Controller.DestroyActor();
		return 4;
	}
	if (Decorator.IsDecoratorObserverActive())
	{
		Controller.DestroyActor();
		return 5;
	}

	UClass DecClass = UCustomThresholdBTDecorator::StaticClass();
	if (DecClass.FindFunctionByName(FName("PerformConditionCheckAI")) == nullptr
		|| DecClass.FindFunctionByName(FName("PerformConditionCheck")) == nullptr)
	{
		Controller.DestroyActor();
		return 6;
	}

	Decorator.bAllowExecution = false;
	if (Decorator.bAllowExecution)
	{
		Controller.DestroyActor();
		return 7;
	}

	Controller.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin bt-task-blueprint-base-subclass
 * @summary Verify subclassing UBTTask_BlueprintBase with BlueprintOverride execute, tick, abort hooks, and task state queries.
 */
UCLASS()
class UCustomPatrolBTTask : UBTTask_BlueprintBase
{
	UPROPERTY()
	int32 ExecuteCalls = 0;

	UPROPERTY()
	int32 TickCalls = 0;

	UPROPERTY()
	int32 AbortCalls = 0;

	UFUNCTION(BlueprintOverride)
	void ExecuteAI(AAIController OwnerController, APawn ControlledPawn)
	{
		ExecuteCalls += 1;
		SetFinishOnMessage(FName("PatrolDone"));
	}

	UFUNCTION(BlueprintOverride)
	void TickAI(AAIController OwnerController, APawn ControlledPawn, float32 DeltaSeconds)
	{
		TickCalls += 1;
	}

	UFUNCTION(BlueprintOverride)
	void AbortAI(AAIController OwnerController, APawn ControlledPawn)
	{
		AbortCalls += 1;
	}
}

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

	UBehaviorTreeComponent BTComp = Cast<UBehaviorTreeComponent>(
		NewObject(Controller, UBehaviorTreeComponent::StaticClass()));
	UCustomPatrolBTTask TaskNode = Cast<UCustomPatrolBTTask>(
		NewObject(BTComp, UCustomPatrolBTTask::StaticClass()));
	if (BTComp == nullptr || TaskNode == nullptr)
	{
		Controller.DestroyActor();
		return 3;
	}

	if (TaskNode.IsTaskExecuting())
	{
		Controller.DestroyActor();
		return 4;
	}
	if (TaskNode.IsTaskAborting())
	{
		Controller.DestroyActor();
		return 5;
	}

	UClass TaskClass = UCustomPatrolBTTask::StaticClass();
	if (TaskClass.FindFunctionByName(FName("ReceiveExecuteAI")) == nullptr
		|| TaskClass.FindFunctionByName(FName("ReceiveTickAI")) == nullptr
		|| TaskClass.FindFunctionByName(FName("ReceiveAbortAI")) == nullptr)
	{
		Controller.DestroyActor();
		return 6;
	}

	Controller.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin bt-service-blueprint-base-subclass
 * @summary Verify subclassing UBTService_BlueprintBase with BlueprintOverride activation, search start, tick, deactivation, and active query.
 */
UCLASS()
class UCustomScannerBTService : UBTService_BlueprintBase
{
	UPROPERTY()
	int32 ActivationCount = 0;

	UPROPERTY()
	int32 SearchStartCount = 0;

	UPROPERTY()
	int32 TickCount = 0;

	UPROPERTY()
	int32 DeactivationCount = 0;

	UFUNCTION(BlueprintOverride)
	void ActivationAI(AAIController OwnerController, APawn ControlledPawn)
	{
		ActivationCount += 1;
	}

	UFUNCTION(BlueprintOverride)
	void SearchStartAI(AAIController OwnerController, APawn ControlledPawn)
	{
		SearchStartCount += 1;
	}

	UFUNCTION(BlueprintOverride)
	void TickAI(AAIController OwnerController, APawn ControlledPawn, float32 DeltaSeconds)
	{
		TickCount += 1;
	}

	UFUNCTION(BlueprintOverride)
	void DeactivationAI(AAIController OwnerController, APawn ControlledPawn)
	{
		DeactivationCount += 1;
	}
}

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

	UBehaviorTreeComponent BTComp = Cast<UBehaviorTreeComponent>(
		NewObject(Controller, UBehaviorTreeComponent::StaticClass()));
	UCustomScannerBTService ServiceNode = Cast<UCustomScannerBTService>(
		NewObject(BTComp, UCustomScannerBTService::StaticClass()));
	if (BTComp == nullptr || ServiceNode == nullptr)
	{
		Controller.DestroyActor();
		return 3;
	}

	if (ServiceNode.IsServiceActive())
	{
		Controller.DestroyActor();
		return 4;
	}

	UClass ServiceClass = UCustomScannerBTService::StaticClass();
	if (ServiceClass.FindFunctionByName(FName("ReceiveActivationAI")) == nullptr
		|| ServiceClass.FindFunctionByName(FName("ReceiveSearchStartAI")) == nullptr
		|| ServiceClass.FindFunctionByName(FName("ReceiveTickAI")) == nullptr
		|| ServiceClass.FindFunctionByName(FName("ReceiveDeactivationAI")) == nullptr)
	{
		Controller.DestroyActor();
		return 5;
	}

	Controller.DestroyActor();
	return 0;
}
/** @end */
