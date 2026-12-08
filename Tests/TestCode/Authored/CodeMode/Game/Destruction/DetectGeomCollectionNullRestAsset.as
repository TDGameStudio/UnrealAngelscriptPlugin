/**
 * @version v1
 * @summary Detects GeometryCollection components with missing RestCollection assets, zero geometry transforms, or disabled physics simulation.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosDestruction
 *
 * detect-geometry-collection-rest-collection-null-or-empty
 */
/**
 * @begin detect-geometry-collection-rest-collection-null-or-empty
 * @summary Scans live UGeometryCollectionComponent instances for null RestCollection references, empty transform arrays, or inactive simulation flags.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for GeometryCollection RestCollection audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 TotalComponents = 0;
int32 NullAssetCount = 0;
int32 EmptyCollectionCount = 0;
int32 DisabledSimCount = 0;
FJsonArray Findings;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UGeometryCollectionComponent> GeoComps;
	Actor.GetComponentsByClass(GeoComps);
	for (int32 CompIdx = 0; CompIdx < GeoComps.Num(); ++CompIdx)
	{
		UGeometryCollectionComponent Geo = GeoComps[CompIdx];
		if (Geo == nullptr)
		{
			continue;
		}

		TotalComponents++;
		FChaosRestCollectionStatus Status = ChaosDestructionDebug::GetRestCollectionStatus(Geo);
		bool bNullAsset = !Status.bHasRestCollection;
		bool bEmpty = Status.bHasRestCollection && Status.TransformCount <= 0;
		bool bNoSim = !Geo.IsSimulatingPhysics() && Status.bSimulatePhysicsFlag;

		if (bNullAsset)
		{
			NullAssetCount++;
		}
		if (bEmpty)
		{
			EmptyCollectionCount++;
		}
		if (bNoSim)
		{
			DisabledSimCount++;
		}

		if (bNullAsset || bEmpty || bNoSim)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Geo.GetName()));
			Item.SetBoolField("missingRestCollection", bNullAsset);
			Item.SetBoolField("emptyTransforms", bEmpty);
			Item.SetBoolField("simulationNotRunning", bNoSim);
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalComponents", TotalComponents);
Report.SetNumberField("nullAssetCount", NullAssetCount);
Report.SetNumberField("emptyCollectionCount", EmptyCollectionCount);
Report.SetNumberField("disabledSimCount", DisabledSimCount);
Report.SetArrayField("findings", Findings);

if (Findings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} misconfigured GeometryCollection components (null={}, empty={}, inactiveSim={}).", Findings.Num(), NullAssetCount, EmptyCollectionCount, DisabledSimCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} GeometryCollection components have valid RestCollection assets and simulation state.", TotalComponents);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
