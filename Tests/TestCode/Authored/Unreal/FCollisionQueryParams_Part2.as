/**
 * @version v1
 * @summary FCollisionQueryParams fixture suite part 2 split from FCollisionQueryParams.as.
 * @topic Unreal
 * @topic FCollisionQueryParams
 */
/**
 * @begin FCollisionQueryParams-MutationAndLifecycle_02-add-ignored-actor
 * @summary SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveAddIgnoredActorNominal
 * @summary SetupOwner=Runner.
 * @covers FCollisionQueryParams.add-ignored-actor
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveAddIgnoredActorNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_FCollisionQueryParams_MutationAndLifecycle_02 setup: required Actor is null");
	}
	FComponentQueryParams Params;
	AActor NullActor;
	Params.AddIgnoredActor(NullActor);
	int32 AfterNull = Params.GetIgnoredActors().Num();
	Params.AddIgnoredActor(Actor);
	int32 AfterActor = Params.GetIgnoredActors().Num();
	uint32 ActorId = 42;
	Params.AddIgnoredActor(ActorId);
	TArray<uint32> Ids = Params.GetIgnoredActors();
	bool bIdStored = false;
	for (int32 Index = 0; Index < Ids.Num(); ++Index)
	{
		if (Ids[Index] == 42)
		{
			bIdStored = true;
		}
	}
	return AfterNull == 0 && AfterActor == 1 && bIdStored;
}
/** @end */
/**
 * @begin FCollisionQueryParams-MutationAndLifecycle_02-add-ignored-actors
 * @summary SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveAddIgnoredActorsNominal
 * @summary SetupOwner=Runner.
 * @covers FCollisionQueryParams.add-ignored-actors
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveAddIgnoredActorsNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_FCollisionQueryParams_MutationAndLifecycle_02 setup: required Actor is null");
	}
	FComponentQueryParams Params;
	TArray<AActor> Actors;
	Actors.Add(Actor);
	AActor NullActor;
	Actors.Add(NullActor);
	Params.AddIgnoredActors(Actors);
	int32 AfterActors = Params.GetIgnoredActors().Num();

	TArray<const AActor> ConstActors;
	ConstActors.Add(Actor);
	Params.AddIgnoredActors(ConstActors);
	int32 AfterConst = Params.GetIgnoredActors().Num();
	return AfterActors == 1 && AfterConst >= AfterActors;
}
/** @end */
/**
 * @begin FCollisionQueryParams-MutationAndLifecycle_02-add-ignored-components
 * @summary SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveAddIgnoredComponentsNominal
 * @summary SetupOwner=Runner.
 * @covers FCollisionQueryParams.add-ignored-components
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveAddIgnoredComponentsNominal(UPrimitiveComponent IgnoreComponent)
{
	if (IgnoreComponent == nullptr)
	{
		throw("TS_FCollisionQueryParams_MutationAndLifecycle_02 setup: required IgnoreComponent is null");
	}
	FComponentQueryParams Params;
	TArray<UPrimitiveComponent> Components;
	Components.Add(IgnoreComponent);
	UPrimitiveComponent NullComponent;
	Components.Add(NullComponent);
	Params.AddIgnoredComponents(Components);
	int32 After = Params.GetIgnoredComponents().Num();
	return After == 1;
}
/** @end */
/**
 * @begin FCollisionQueryParams-MutationAndLifecycle_02-add-ignored-component-likely-duplicated-root
 * @summary SetupOwner=Runner.
 * @topic Unreal
 */
/**
 * @function ObserveAddIgnoredComponentLikelyDuplicatedRootNominal
 * @summary SetupOwner=Runner.
 * @covers FCollisionQueryParams.add-ignored-component-likely-duplicated-root
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveAddIgnoredComponentLikelyDuplicatedRootNominal(UPrimitiveComponent IgnoreComponent)
{
	if (IgnoreComponent == nullptr)
	{
		throw("TS_FCollisionQueryParams_MutationAndLifecycle_02 setup: required IgnoreComponent is null");
	}
	FComponentQueryParams Params;
	UPrimitiveComponent NullComponent;
	Params.AddIgnoredComponent_LikelyDuplicatedRoot(NullComponent);
	int32 AfterNull = Params.GetIgnoredComponents().Num();
	Params.AddIgnoredComponent_LikelyDuplicatedRoot(IgnoreComponent);
	int32 AfterRoot = Params.GetIgnoredComponents().Num();
	Params.AddIgnoredComponent_LikelyDuplicatedRoot(IgnoreComponent);
	int32 AfterDuplicate = Params.GetIgnoredComponents().Num();
	return AfterNull == 0 && AfterRoot == 1 && AfterDuplicate >= AfterRoot;
}
/** @end */
/**
 * @begin add-object-types-to-query
 * @summary returns a new container.
 * @topic Unreal
 */
/**
 * @function ObserveAddObjectTypesToQueryNominal
 * @summary returns a new container.
 * @covers FCollisionQueryParams.add-object-types-to-query
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveAddObjectTypesToQueryNominal()
{
	FCollisionObjectQueryParams Params;
	bool bEmptyInvalid = Params.IsValid();
	Params.AddObjectTypesToQuery(ECollisionChannel::WorldStatic);
	bool bWorldStaticValid = Params.IsValid();
	Params.AddObjectTypesToQuery(ECollisionChannel::Pawn);
	int64 Bits = Params.GetObjectTypesToQuery();
	return !bEmptyInvalid && bWorldStaticValid && Bits != 0;
}
/** @end */
/**
 * @begin remove-object-types-to-query
 * @summary returns a new container.
 * @topic Unreal
 */
/**
 * @function ObserveRemoveObjectTypesToQueryNominal
 * @summary returns a new container.
 * @covers FCollisionQueryParams.remove-object-types-to-query
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveRemoveObjectTypesToQueryNominal()
{
	FCollisionObjectQueryParams Params;
	Params.AddObjectTypesToQuery(ECollisionChannel::WorldStatic);
	Params.AddObjectTypesToQuery(ECollisionChannel::Pawn);
	Params.RemoveObjectTypesToQuery(ECollisionChannel::Pawn);
	bool bStillValid = Params.IsValid();
	Params.RemoveObjectTypesToQuery(ECollisionChannel::WorldStatic);
	bool bEmptyAfterRemove = Params.IsValid();
	return bStillValid && !bEmptyAfterRemove;
}
/** @end */
/**
 * @begin set-object-types-to-query
 * @summary returns a new container.
 * @topic Unreal
 */
/**
 * @function ObserveSetObjectTypesToQueryNominal
 * @summary returns a new container.
 * @covers FCollisionQueryParams.set-object-types-to-query
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSetObjectTypesToQueryNominal()
{
	FCollisionObjectQueryParams Params;
	Params.SetObjectTypesToQuery(1);
	int64 One = Params.GetObjectTypesToQuery();
	bool bOneValid = Params.IsValid();
	Params.SetObjectTypesToQuery(0);
	int64 Zero = Params.GetObjectTypesToQuery();
	bool bZeroInvalid = Params.IsValid();
	return One == 1 && bOneValid && Zero == 0 && !bZeroInvalid;
}
/** @end */
/**
 * @begin set-response
 * @summary returns a new container.
 * @topic Unreal
 */
/**
 * @function ObserveSetResponseNominal
 * @summary returns a new container.
 * @covers FCollisionQueryParams.set-response
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSetResponseNominal()
{
	FCollisionResponseContainer Responses(ECollisionResponse::ECR_Ignore);
	bool bChanged = Responses.SetResponse(ECollisionChannel::Visibility, ECollisionResponse::ECR_Block);
	bool bRepeatUnchanged = Responses.SetResponse(ECollisionChannel::Visibility, ECollisionResponse::ECR_Block);
	ECollisionResponse After = Responses.GetResponse(ECollisionChannel::Visibility);
	return bChanged && !bRepeatUnchanged && After == ECollisionResponse::ECR_Block;
}
/** @end */
/**
 * @begin set-all-channels
 * @summary returns a new container.
 * @topic Unreal
 */
/**
 * @function ObserveSetAllChannelsNominal
 * @summary returns a new container.
 * @covers FCollisionQueryParams.set-all-channels
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSetAllChannelsNominal()
{
	FCollisionResponseContainer Responses(ECollisionResponse::ECR_Ignore);
	bool bChanged = Responses.SetAllChannels(ECollisionResponse::ECR_Block);
	bool bRepeatUnchanged = Responses.SetAllChannels(ECollisionResponse::ECR_Block);
	ECollisionResponse Visibility = Responses.GetResponse(ECollisionChannel::Visibility);
	ECollisionResponse WorldStatic = Responses.GetResponse(ECollisionChannel::WorldStatic);
	return bChanged && !bRepeatUnchanged && Visibility == ECollisionResponse::ECR_Block && WorldStatic == ECollisionResponse::ECR_Block;
}
/** @end */
/**
 * @begin create-min-container
 * @summary returns a new container.
 * @topic Unreal
 */
/**
 * @function ObserveCreateMinContainerNominal
 * @summary returns a new container.
 * @covers FCollisionQueryParams.create-min-container
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveCreateMinContainerNominal()
{
	FCollisionResponseContainer A(ECollisionResponse::ECR_Block);
	A.SetResponse(ECollisionChannel::Visibility, ECollisionResponse::ECR_Overlap);
	A.SetResponse(ECollisionChannel::WorldStatic, ECollisionResponse::ECR_Ignore);
	FCollisionResponseContainer B(ECollisionResponse::ECR_Ignore);
	B.SetResponse(ECollisionChannel::Visibility, ECollisionResponse::ECR_Block);
	FCollisionResponseContainer Min = FCollisionResponseContainer::CreateMinContainer(A, B);
	ECollisionResponse Visibility = Min.GetResponse(ECollisionChannel::Visibility);
	ECollisionResponse WorldStatic = Min.GetResponse(ECollisionChannel::WorldStatic);
	return Visibility == ECollisionResponse::ECR_Overlap && WorldStatic == ECollisionResponse::ECR_Ignore;
}
/** @end */
/**
 * @begin equerymobilitytype-any-distinct-static
 * @summary EQueryMobilityType::Any is distinct from Static.
 * @topic Unreal
 */
/**
 * @function ObserveSurface002Nominal
 * @summary EQueryMobilityType::Any is distinct from Static.
 * @covers FCollisionQueryParams.equerymobilitytype-any-distinct-static
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface002Nominal()
{
	EQueryMobilityType Any = EQueryMobilityType::Any;
	return Any != EQueryMobilityType::Static;
}
/** @end */
/**
 * @begin equerymobilitytype-static-distinct-dynamic
 * @summary EQueryMobilityType::Static is distinct from Dynamic.
 * @topic Unreal
 */
/**
 * @function ObserveSurface003Nominal
 * @summary EQueryMobilityType::Static is distinct from Dynamic.
 * @covers FCollisionQueryParams.equerymobilitytype-static-distinct-dynamic
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface003Nominal()
{
	EQueryMobilityType Static = EQueryMobilityType::Static;
	return Static != EQueryMobilityType::Dynamic;
}
/** @end */
/**
 * @begin equerymobilitytype-dynamic-distinct-any
 * @summary EQueryMobilityType::Dynamic is distinct from Any.
 * @topic Unreal
 */
/**
 * @function ObserveSurface004Nominal
 * @summary EQueryMobilityType::Dynamic is distinct from Any.
 * @covers FCollisionQueryParams.equerymobilitytype-dynamic-distinct-any
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface004Nominal()
{
	EQueryMobilityType Dynamic = EQueryMobilityType::Dynamic;
	return Dynamic != EQueryMobilityType::Any;
}
/** @end */
/**
 * @begin ecollisionobjectqueryinittype-allobjects-distinct-allstaticobjects
 * @summary ECollisionObjectQueryInitType::AllObjects is distinct from AllStaticObjects.
 * @topic Unreal
 */
/**
 * @function ObserveSurface006Nominal
 * @summary ECollisionObjectQueryInitType::AllObjects is distinct from AllStaticObjects.
 * @covers FCollisionQueryParams.ecollisionobjectqueryinittype-allobjects-distinct-allstaticobjects
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface006Nominal()
{
	ECollisionObjectQueryInitType AllObjects = ECollisionObjectQueryInitType::AllObjects;
	return AllObjects != ECollisionObjectQueryInitType::AllStaticObjects;
}
/** @end */
/**
 * @begin ecollisionobjectqueryinittype-allstaticobjects-distinct-alldynamicobjects
 * @summary ECollisionObjectQueryInitType::AllStaticObjects is distinct from AllDynamicObjects.
 * @topic Unreal
 */
/**
 * @function ObserveSurface007Nominal
 * @summary ECollisionObjectQueryInitType::AllStaticObjects is distinct from AllDynamicObjects.
 * @covers FCollisionQueryParams.ecollisionobjectqueryinittype-allstaticobjects-distinct-alldynamicobjects
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface007Nominal()
{
	ECollisionObjectQueryInitType AllStaticObjects = ECollisionObjectQueryInitType::AllStaticObjects;
	return AllStaticObjects != ECollisionObjectQueryInitType::AllDynamicObjects;
}
/** @end */
/**
 * @begin ecollisionobjectqueryinittype-alldynamicobjects-distinct-allobjects
 * @summary ECollisionObjectQueryInitType::AllDynamicObjects is distinct from AllObjects.
 * @topic Unreal
 */
/**
 * @function ObserveSurface008Nominal
 * @summary ECollisionObjectQueryInitType::AllDynamicObjects is distinct from AllObjects.
 * @covers FCollisionQueryParams.ecollisionobjectqueryinittype-alldynamicobjects-distinct-allobjects
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface008Nominal()
{
	ECollisionObjectQueryInitType AllDynamicObjects = ECollisionObjectQueryInitType::AllDynamicObjects;
	return AllDynamicObjects != ECollisionObjectQueryInitType::AllObjects;
}
/** @end */
/**
 * @begin oracle-tostring-non-empty
 * @summary Oracle: ToString is non-empty.
 * @topic Unreal
 */
/**
 * @function ObserveSurface017Nominal
 * @summary Oracle: ToString is non-empty.
 * @covers FCollisionQueryParams.oracle-tostring-non-empty
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface017Nominal()
{
	FCollisionQueryParams DefaultQueryParams = FCollisionQueryParams::DefaultQueryParam;
	FString Text = DefaultQueryParams.ToString();
	return DefaultQueryParams.TraceTag == NAME_None && DefaultQueryParams.GetIgnoredActors().Num() == 0 && Text.Len() > 0;
}
/** @end */
/**
 * @begin FCollisionQueryParams-NamespaceAndGlobalFunctions_01-oracle-tostring-non-empty
 * @summary Oracle: ToString is non-empty.
 * @topic Unreal
 */
/**
 * @function ObserveSurface024Nominal
 * @summary Oracle: ToString is non-empty.
 * @covers FCollisionQueryParams.oracle-tostring-non-empty
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface024Nominal()
{
	FComponentQueryParams DefaultComponentParams = FComponentQueryParams::DefaultComponentQueryParams;
	FString Text = DefaultComponentParams.ToString();
	return DefaultComponentParams.TraceTag == NAME_None && DefaultComponentParams.GetIgnoredActors().Num() == 0 && Text.Len() > 0;
}
/** @end */
/**
 * @begin surface-028
 * @summary container.
 * @topic Unreal
 */
/**
 * @function ObserveSurface028Nominal
 * @summary container.
 * @covers FCollisionQueryParams.surface-028
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface028Nominal()
{
	FCollisionResponseParams DefaultResponseParam = FCollisionResponseParams::DefaultResponseParam;
	FCollisionResponseParams Copied = DefaultResponseParam;
	FCollisionResponseContainer DefaultContainer = FCollisionResponseContainer::GetDefaultResponseContainer();
	FCollisionResponseParams FromDefault(DefaultContainer);
	return DefaultContainer.GetResponse(ECollisionChannel::Visibility) == ECollisionResponse::ECR_Block && DefaultContainer.GetResponse(ECollisionChannel::WorldStatic) == ECollisionResponse::ECR_Block;
}
/** @end */
/**
 * @begin oracle-isvalid-false-bitfield
 * @summary Oracle: IsValid is false and the bitfield is 0.
 * @topic Unreal
 */
/**
 * @function ObserveSurface031Nominal
 * @summary Oracle: IsValid is false and the bitfield is 0.
 * @covers FCollisionQueryParams.oracle-isvalid-false-bitfield
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveSurface031Nominal()
{
	FCollisionObjectQueryParams DefaultObjectParams = FCollisionObjectQueryParams::DefaultObjectQueryParam;
	return !DefaultObjectParams.IsValid() && DefaultObjectParams.GetObjectTypesToQuery() == 0;
}
/** @end */
/**
 * @begin equality
 * @summary Equality does not mutate either container.
 * @topic Unreal
 */
/**
 * @function ObserveEqualityNominal
 * @summary Equality does not mutate either container.
 * @covers FCollisionQueryParams.equality
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveEqualityNominal()
{
	FCollisionResponseContainer Left(ECollisionResponse::ECR_Ignore);
	FCollisionResponseContainer Right(ECollisionResponse::ECR_Ignore);
	bool bSame = Left == Right;
	Left.SetResponse(ECollisionChannel::Visibility, ECollisionResponse::ECR_Block);
	bool bDifferent = Left == Right;
	FCollisionResponseContainer Copy(ECollisionResponse::ECR_Ignore);
	Copy.SetResponse(ECollisionChannel::Visibility, ECollisionResponse::ECR_Block);
	bool bCopyMatches = Left == Copy;
	return bSame && !bDifferent && bCopyMatches;
}
/** @end */
/**
 * @begin get-ignored-components
 * @summary is a namespace helper.
 * @topic Unreal
 */
/**
 * @function ObserveGetIgnoredComponentsNominal
 * @summary is a namespace helper.
 * @covers FCollisionQueryParams.get-ignored-components
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetIgnoredComponentsNominal(UPrimitiveComponent IgnoreComponent)
{
	if (IgnoreComponent == nullptr)
	{
		throw("TS_FCollisionQueryParams_Queries_01 setup: required IgnoreComponent is null");
	}
	FCollisionQueryParams QueryParams;
	TArray<uint32> EmptyQuery = QueryParams.GetIgnoredComponents();
	QueryParams.AddIgnoredComponent(IgnoreComponent);
	TArray<uint32> QueryIds = QueryParams.GetIgnoredComponents();

	FComponentQueryParams ComponentParams;
	TArray<uint32> EmptyComponent = ComponentParams.GetIgnoredComponents();
	ComponentParams.AddIgnoredComponent(IgnoreComponent);
	TArray<uint32> ComponentIds = ComponentParams.GetIgnoredComponents();
	return EmptyQuery.Num() == 0 && QueryIds.Num() == 1 && EmptyComponent.Num() == 0 && ComponentIds.Num() == 1;
}
/** @end */
/**
 * @begin get-ignored-actors
 * @summary is a namespace helper.
 * @topic Unreal
 */
/**
 * @function ObserveGetIgnoredActorsNominal
 * @summary is a namespace helper.
 * @covers FCollisionQueryParams.get-ignored-actors
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetIgnoredActorsNominal(AActor Actor)
{
	if (Actor == nullptr)
	{
		throw("TS_FCollisionQueryParams_Queries_01 setup: required Actor is null");
	}
	FCollisionQueryParams QueryParams;
	TArray<uint32> EmptyQuery = QueryParams.GetIgnoredActors();
	QueryParams.AddIgnoredActor(Actor);
	TArray<uint32> QueryIds = QueryParams.GetIgnoredActors();

	FComponentQueryParams ComponentParams;
	TArray<uint32> EmptyComponent = ComponentParams.GetIgnoredActors();
	ComponentParams.AddIgnoredActor(Actor);
	TArray<uint32> ComponentIds = ComponentParams.GetIgnoredActors();
	return EmptyQuery.Num() == 0 && QueryIds.Num() == 1 && EmptyComponent.Num() == 0 && ComponentIds.Num() == 1;
}
/** @end */
/**
 * @begin get-object-types-to-query
 * @summary is a namespace helper.
 * @topic Unreal
 */
/**
 * @function ObserveGetObjectTypesToQueryNominal
 * @summary is a namespace helper.
 * @covers FCollisionQueryParams.get-object-types-to-query
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetObjectTypesToQueryNominal()
{
	FCollisionObjectQueryParams Empty;
	int64 EmptyBits = Empty.GetObjectTypesToQuery();
	FCollisionObjectQueryParams AllObjects(ECollisionObjectQueryInitType::AllObjects);
	int64 AllBits = AllObjects.GetObjectTypesToQuery();
	return EmptyBits == 0 && AllBits != 0;
}
/** @end */
/**
 * @begin get-query-bitfield-64
 * @summary is a namespace helper.
 * @topic Unreal
 */
/**
 * @function ObserveGetQueryBitfield64Nominal
 * @summary is a namespace helper.
 * @covers FCollisionQueryParams.get-query-bitfield-64
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetQueryBitfield64Nominal()
{
	FCollisionObjectQueryParams Empty;
	int64 EmptyBits = Empty.GetQueryBitfield64();
	FCollisionObjectQueryParams WorldStatic(ECollisionChannel::WorldStatic);
	int64 WorldStaticBits = WorldStatic.GetQueryBitfield64();
	return EmptyBits == 0 && WorldStaticBits != 0;
}
/** @end */
/**
 * @begin is-valid
 * @summary is a namespace helper.
 * @topic Unreal
 */
/**
 * @function ObserveIsValidNominal
 * @summary is a namespace helper.
 * @covers FCollisionQueryParams.is-valid
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsValidNominal()
{
	FCollisionObjectQueryParams Empty;
	bool bEmptyInvalid = Empty.IsValid();
	FCollisionObjectQueryParams WorldStatic(ECollisionChannel::WorldStatic);
	bool bWorldStaticValid = WorldStatic.IsValid();
	FCollisionObjectQueryParams AllObjects(ECollisionObjectQueryInitType::AllObjects);
	bool bAllObjectsValid = AllObjects.IsValid();
	return !bEmptyInvalid && bWorldStaticValid && bAllObjectsValid;
}
/** @end */
/**
 * @begin is-valid-object-query
 * @summary is a namespace helper.
 * @topic Unreal
 */
/**
 * @function ObserveIsValidObjectQueryNominal
 * @summary is a namespace helper.
 * @covers FCollisionQueryParams.is-valid-object-query
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveIsValidObjectQueryNominal()
{
	bool bWorldStatic = FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::WorldStatic);
	bool bPawn = FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::Pawn);
	bool bVisibility = FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::Visibility);
	bool bCamera = FCollisionObjectQueryParams::IsValidObjectQuery(ECollisionChannel::Camera);
	return bWorldStatic && bPawn && !bVisibility && !bCamera;
}
/** @end */
/**
 * @begin get-collision-channel-from-overlap-filter
 * @summary is a namespace helper.
 * @topic Unreal
 */
/**
 * @function ObserveGetCollisionChannelFromOverlapFilterNominal
 * @summary is a namespace helper.
 * @covers FCollisionQueryParams.get-collision-channel-from-overlap-filter
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetCollisionChannelFromOverlapFilterNominal()
{
	ECollisionObjectQueryInitType All = FCollisionObjectQueryParams::GetCollisionChannelFromOverlapFilter(EOverlapFilterOption::OverlapFilter_All);
	ECollisionObjectQueryInitType DynamicOnly = FCollisionObjectQueryParams::GetCollisionChannelFromOverlapFilter(EOverlapFilterOption::OverlapFilter_DynamicOnly);
	ECollisionObjectQueryInitType StaticOnly = FCollisionObjectQueryParams::GetCollisionChannelFromOverlapFilter(EOverlapFilterOption::OverlapFilter_StaticOnly);
	return All == ECollisionObjectQueryInitType::AllObjects && DynamicOnly == ECollisionObjectQueryInitType::AllDynamicObjects && StaticOnly == ECollisionObjectQueryInitType::AllStaticObjects;
}
/** @end */
/**
 * @begin get-response
 * @summary is a namespace helper.
 * @topic Unreal
 */
/**
 * @function ObserveGetResponseNominal
 * @summary is a namespace helper.
 * @covers FCollisionQueryParams.get-response
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetResponseNominal()
{
	FCollisionResponseContainer IgnoreAll(ECollisionResponse::ECR_Ignore);
	ECollisionResponse VisibilityIgnore = IgnoreAll.GetResponse(ECollisionChannel::Visibility);
	IgnoreAll.SetResponse(ECollisionChannel::Visibility, ECollisionResponse::ECR_Block);
	ECollisionResponse VisibilityBlock = IgnoreAll.GetResponse(ECollisionChannel::Visibility);
	ECollisionResponse WorldStatic = IgnoreAll.GetResponse(ECollisionChannel::WorldStatic);
	return VisibilityIgnore == ECollisionResponse::ECR_Ignore && VisibilityBlock == ECollisionResponse::ECR_Block && WorldStatic == ECollisionResponse::ECR_Ignore;
}
/** @end */
/**
 * @begin get-default-response-container
 * @summary Do not assume exclusive ownership.
 * @topic Unreal
 */
/**
 * @function ObserveGetDefaultResponseContainerNominal
 * @summary Do not assume exclusive ownership.
 * @covers FCollisionQueryParams.get-default-response-container
 * @inputs FCollisionQueryParams values exercised by this observe
 * @return true when the observe comparison holds
 */
bool ObserveGetDefaultResponseContainerNominal()
{
	FCollisionResponseContainer First = FCollisionResponseContainer::GetDefaultResponseContainer();
	FCollisionResponseContainer Second = FCollisionResponseContainer::GetDefaultResponseContainer();
	FCollisionResponseContainer IgnoreAll(ECollisionResponse::ECR_Ignore);
	ECollisionResponse Visibility = First.GetResponse(ECollisionChannel::Visibility);
	return First == Second && !(First == IgnoreAll) && Visibility == ECollisionResponse::ECR_Block;
}
/** @end */
