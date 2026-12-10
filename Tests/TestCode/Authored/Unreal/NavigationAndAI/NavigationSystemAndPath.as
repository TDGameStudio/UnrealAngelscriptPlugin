/**
 * @summary Verify NavigationSystemV1, NavigationPath, NavModifier, NavInvoker, NavLinkProxy, and NavLocalGridManager APIs in a headless game world.
 * @topic Unreal, NavigationAndAI, GameTest, UnrealApiGame, UnrealApiBind
 */

/**
 * @begin nav-system-and-path-queries
 * @summary Verify UNavigationSystemV1 queries, invoker registration, tile generation settings, and UNavigationPath inspection.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	bool bBuilding = UNavigationSystemV1::IsNavigationBeingBuilt();
	if (bBuilding)
	{
		return 2;
	}

	FVector Projected = FVector::ZeroVector;
	ANavigationData NullNavData = nullptr;
	TSubclassOf<UNavigationQueryFilter> NullFilter;
	bool bProjected = UNavigationSystemV1::ProjectPointToNavigation(
		FVector(0.0, 0.0, 0.0),
		Projected,
		NullNavData,
		NullFilter,
		FVector(100.0, 100.0, 100.0));
	if (bProjected && Projected.ContainsNaN())
	{
		return 3;
	}

	AActor InvokerActor = SpawnActor(AActor::StaticClass(), FVector(100.0, 200.0, 0.0), FRotator::ZeroRotator);
	if (InvokerActor == nullptr)
	{
		return 4;
	}

	UNavigationSystemV1 NavSys = UNavigationSystemV1::GetNavigationSystem();
	if (NavSys != nullptr)
	{
		NavSys.SetMaxSimultaneousTileGenerationJobsCount(4);
		NavSys.RegisterNavigationInvoker(InvokerActor, 1500.0f, 3000.0f);
		NavSys.UnregisterNavigationInvoker(InvokerActor);
		NavSys.ResetMaxSimultaneousTileGenerationJobsCount();
	}

	UNavigationPath NavPath = Cast<UNavigationPath>(NewObject(GetTransientPackage(), UNavigationPath::StaticClass()));
	if (NavPath == nullptr)
	{
		InvokerActor.DestroyActor();
		return 5;
	}

	if (NavPath.IsValid())
	{
		InvokerActor.DestroyActor();
		return 6;
	}
	if (NavPath.IsPartial())
	{
		InvokerActor.DestroyActor();
		return 7;
	}
	if (NavPath.GetPathLength() > 0.0)
	{
		InvokerActor.DestroyActor();
		return 8;
	}
	if (NavPath.GetPathCost() > 0.0)
	{
		InvokerActor.DestroyActor();
		return 9;
	}

	FString DebugStr = NavPath.GetDebugString();
	if (DebugStr.IsEmpty())
	{
		InvokerActor.DestroyActor();
		return 10;
	}

	InvokerActor.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin nav-modifiers-invoker-and-link-proxy
 * @summary Verify UNavModifierComponent, ANavModifierVolume, UNavigationInvokerComponent, and ANavLinkProxy smart link state.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	AActor HostActor = SpawnActor(AActor::StaticClass(), FVector::ZeroVector, FRotator::ZeroRotator);
	if (HostActor == nullptr)
	{
		return 2;
	}

	UNavModifierComponent ModifierComp = Cast<UNavModifierComponent>(
		NewObject(HostActor, UNavModifierComponent::StaticClass()));
	if (ModifierComp == nullptr)
	{
		HostActor.DestroyActor();
		return 3;
	}
	ModifierComp.SetAreaClass(UNavArea_Null::StaticClass());
	ModifierComp.SetAreaClass(UNavArea_Default::StaticClass());

	UNavigationInvokerComponent InvokerComp = Cast<UNavigationInvokerComponent>(
		NewObject(HostActor, UNavigationInvokerComponent::StaticClass()));
	if (InvokerComp == nullptr)
	{
		HostActor.DestroyActor();
		return 4;
	}
	if (InvokerComp.TileGenerationRadius <= 0.0f || InvokerComp.TileRemovalRadius <= 0.0f)
	{
		HostActor.DestroyActor();
		return 5;
	}

	ANavModifierVolume ModifierVolume = Cast<ANavModifierVolume>(
		SpawnActor(ANavModifierVolume::StaticClass(), FVector(50.0, 0.0, 0.0), FRotator::ZeroRotator));
	if (ModifierVolume == nullptr)
	{
		HostActor.DestroyActor();
		return 6;
	}
	ModifierVolume.SetAreaClass(UNavArea_Obstacle::StaticClass());

	ANavLinkProxy LinkProxy = Cast<ANavLinkProxy>(
		SpawnActor(ANavLinkProxy::StaticClass(), FVector(200.0, 0.0, 0.0), FRotator::ZeroRotator));
	if (LinkProxy == nullptr)
	{
		ModifierVolume.DestroyActor();
		HostActor.DestroyActor();
		return 7;
	}

	LinkProxy.SetSmartLinkEnabled(false);
	if (LinkProxy.IsSmartLinkEnabled())
	{
		LinkProxy.DestroyActor();
		ModifierVolume.DestroyActor();
		HostActor.DestroyActor();
		return 8;
	}

	LinkProxy.SetSmartLinkEnabled(true);
	if (!LinkProxy.IsSmartLinkEnabled())
	{
		LinkProxy.DestroyActor();
		ModifierVolume.DestroyActor();
		HostActor.DestroyActor();
		return 9;
	}

	LinkProxy.DestroyActor();
	ModifierVolume.DestroyActor();
	HostActor.DestroyActor();
	return 0;
}
/** @end */

/**
 * @begin nav-local-grid-manager-lifecycle
 * @summary Verify UNavLocalGridManager density configuration, box grid creation, path query, and grid removal.
 */
int VerifyGroup(UWorld World)
{
	if (World == nullptr)
	{
		return 1;
	}

	UNavLocalGridManager::SetLocalNavigationGridDensity(50.0f);

	int32 GridId = UNavLocalGridManager::AddLocalNavigationGridForBox(
		FVector(0.0, 0.0, 0.0),
		FVector(100.0, 100.0, 50.0),
		FRotator::ZeroRotator,
		5,
		100.0f,
		true);

	TArray<FVector> PathPoints;
	bool bFoundPath = UNavLocalGridManager::FindLocalNavigationGridPath(
		FVector(-200.0, 0.0, 0.0),
		FVector(200.0, 0.0, 0.0),
		PathPoints);
	if (bFoundPath && PathPoints.Num() == 0)
	{
		UNavLocalGridManager::RemoveLocalNavigationGrid(GridId, true);
		return 2;
	}

	UNavLocalGridManager::RemoveLocalNavigationGrid(GridId, true);
	return 0;
}
/** @end */
