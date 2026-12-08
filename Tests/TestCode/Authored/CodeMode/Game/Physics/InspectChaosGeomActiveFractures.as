/**
 * @version v1
 * @summary Audits active Chaos GeometryCollection destruction components for fractured piece counts and non-sleeping debris budget overruns.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * inspect-chaos-geom-active-fractures
 */
/**
 * @begin inspect-chaos-geom-active-fractures
 * @summary Inspects UGeometryCollectionComponent physics proxies to count active fractured clusters, dynamic debris particles, and unculled shards.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for GeometryCollection fracture audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 TotalCollections = 0;
int32 ActiveDynamicShards = 0;
int32 OverBudgetCollections = 0;
int32 ShardBudgetPerActor = 128;
FJsonArray HeavyCollections;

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

		TotalCollections++;
		FChaosGeometryCollectionStats GeoStats = ChaosDebug::GetGeometryCollectionStats(Geo);
		ActiveDynamicShards += GeoStats.AwakeDynamicPieces;

		if (GeoStats.AwakeDynamicPieces > ShardBudgetPerActor)
		{
			OverBudgetCollections++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Geo.GetName()));
			Item.SetNumberField("totalPieces", GeoStats.TotalPieces);
			Item.SetNumberField("awakeDynamicPieces", GeoStats.AwakeDynamicPieces);
			Item.SetNumberField("activeClusters", GeoStats.ActiveClusterCount);
			HeavyCollections.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("geometryCollectionCount", TotalCollections);
Report.SetNumberField("totalAwakeDynamicShards", ActiveDynamicShards);
Report.SetNumberField("overBudgetCollections", OverBudgetCollections);
Report.SetArrayField("heavyCollections", HeavyCollections);

if (OverBudgetCollections > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} GeometryCollections exceeding {} awake shards (total {}).", OverBudgetCollections, ShardBudgetPerActor, ActiveDynamicShards);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} GeometryCollections with {} awake dynamic shards.", TotalCollections, ActiveDynamicShards);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
