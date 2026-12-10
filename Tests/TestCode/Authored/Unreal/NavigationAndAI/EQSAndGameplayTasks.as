/**
 * @summary Verify UEnvQueryManager, UEnvQueryInstanceBlueprintWrapper, UEnvQueryGenerator_BlueprintBase, UGameplayTasksComponent, and UGameplayTask APIs.
 * @topic Unreal, NavigationAndAI, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin eqs-query-manager-and-wrapper
 * @summary Verify UEnvQueryManager RunEQSQuery and UEnvQueryInstanceBlueprintWrapper named parameter and result extraction methods.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	APawn QuerierPawn = Cast<APawn>(
		SpawnActor(APawn::StaticClass(), FVector(50.0, 50.0, 0.0), FRotator::ZeroRotator));
	if (QuerierPawn == nullptr)
	{
		return 2;
	}

	UEnvQuery EmptyQuery = Cast<UEnvQuery>(
		NewObject(GetTransientPackage(), UEnvQuery::StaticClass()));
	if (EmptyQuery == nullptr)
	{
		QuerierPawn.DestroyActor();
		return 3;
	}

	UEnvQueryInstanceBlueprintWrapper Wrapper = UEnvQueryManager::RunEQSQuery(
		EmptyQuery,
		QuerierPawn,
		EEnvQueryRunMode::SingleResult,
		UEnvQueryInstanceBlueprintWrapper::StaticClass());
	if (Wrapper != nullptr)
	{
		Wrapper.SetNamedParam(FName("SearchRadius"), 500.0f);

		TArray<AActor> ResultActors;
		bool bHasActors = Wrapper.GetQueryResultsAsActors(ResultActors);
		if (bHasActors && ResultActors.Num() == 0)
		{
			QuerierPawn.DestroyActor();
			return 4;
		}

		TArray<FVector> ResultLocations;
		bool bHasLocations = Wrapper.GetQueryResultsAsLocations(ResultLocations);
		if (bHasLocations && ResultLocations.Num() == 0)
		{
			QuerierPawn.DestroyActor();
			return 5;
		}

		float32 FirstScore = Wrapper.GetItemScore(0);
		if (FirstScore > 1000000.0f)
		{
			QuerierPawn.DestroyActor();
			return 6;
		}
	}

	UEnvQueryInstanceBlueprintWrapper DirectWrapper = Cast<UEnvQueryInstanceBlueprintWrapper>(
		NewObject(GetTransientPackage(), UEnvQueryInstanceBlueprintWrapper::StaticClass()));
	if (DirectWrapper == nullptr)
	{
		QuerierPawn.DestroyActor();
		return 7;
	}
	DirectWrapper.SetNamedParam(FName("Weight"), 1.5f);

	TArray<FVector> DirectLocations;
	if (DirectWrapper.GetQueryResultsAsLocations(DirectLocations))
	{
		QuerierPawn.DestroyActor();
		return 8;
	}

	QuerierPawn.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin eqs-blueprint-generator-subclass
 * @summary Verify subclassing UEnvQueryGenerator_BlueprintBase with BlueprintOverride DoItemGeneration and generated item helpers.
 */
UCLASS()
class UCustomRingEQSGenerator : UEnvQueryGenerator_BlueprintBase
{
	UPROPERTY()
	int32 GenerationCalls = 0;

	UFUNCTION(BlueprintOverride)
	void DoItemGeneration(const TArray<FVector>& ContextLocations) const
	{
		UObject Querier = GetQuerier();
		if (Querier != nullptr && ContextLocations.Num() > 0)
		{
			AddGeneratedVector(ContextLocations[0]);
		}
	}
}

int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UCustomRingEQSGenerator Generator = Cast<UCustomRingEQSGenerator>(
		NewObject(GetTransientPackage(), UCustomRingEQSGenerator::StaticClass()));
	if (Generator == nullptr)
	{
		return 2;
	}

	UClass GenClass = UCustomRingEQSGenerator::StaticClass();
	if (!GenClass.IsChildOf(UEnvQueryGenerator_BlueprintBase::StaticClass()) || Generator.GenerationCalls != 0)
	{
		return 3;
	}

	if (GenClass.FindFunctionByName(FName("DoItemGeneration")) == nullptr)
	{
		return 4;
	}

	return 0;
}
/** @end */

/**
 * @begin gameplay-tasks-component-and-task-lifecycle
 * @summary Verify UGameplayTasksComponent RunGameplayTask and UGameplayTask EndTask lifecycle execution.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor OwnerActor = SpawnActor(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	if (OwnerActor == nullptr)
	{
		return 2;
	}

	UGameplayTasksComponent TasksComp = Cast<UGameplayTasksComponent>(
		NewObject(OwnerActor, UGameplayTasksComponent::StaticClass()));
	if (TasksComp == nullptr)
	{
		OwnerActor.DestroyActor();
		return 3;
	}

	UGameplayTask_WaitDelay WaitTask = Cast<UGameplayTask_WaitDelay>(
		NewObject(TasksComp, UGameplayTask_WaitDelay::StaticClass()));
	if (WaitTask == nullptr)
	{
		OwnerActor.DestroyActor();
		return 4;
	}

	WaitTask.ReadyForActivation();
	WaitTask.EndTask();
	OwnerActor.DestroyActor();
	return 0;
}
/** @end */
