/**
 * @version v1
 * @summary Detects fractured Chaos GeometryCollection debris shards that exceed maximum lifetime budgets and leak solver particles over long sessions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosDestruction
 *
 * detect-geometry-collection-debris-lifetime-leaks
 */
/**
 * @begin detect-geometry-collection-debris-lifetime-leaks
 * @summary Evaluates live debris ages and removal timers on fractured UGeometryCollectionComponent proxies to catch unculled shards.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for GeometryCollection debris lifetime leak detection.");
}

float32 MaxDebrisAgeSeconds = 45.0f;
float32 WorldTime = World.GetTimeSeconds();

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 FracturedCollections = 0;
int32 TotalLeakedShards = 0;
FJsonArray LeakingActors;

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

		FChaosDebrisLifetimeStats LifetimeStats = ChaosDestructionDebug::GetDebrisLifetimeStats(Geo, WorldTime, MaxDebrisAgeSeconds);
		if (LifetimeStats.BrokenPieceCount <= 0)
		{
			continue;
		}

		FracturedCollections++;
		if (LifetimeStats.OverdueShardCount > 0)
		{
			TotalLeakedShards += LifetimeStats.OverdueShardCount;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Geo.GetName()));
			Item.SetNumberField("brokenPieces", LifetimeStats.BrokenPieceCount);
			Item.SetNumberField("overdueShards", LifetimeStats.OverdueShardCount);
			Item.SetNumberField("oldestShardAgeSec", LifetimeStats.OldestShardAgeSeconds);
			Item.SetNumberField("configuredRemovalDuration", LifetimeStats.RemovalDuration);
			LeakingActors.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("worldTimeSeconds", WorldTime);
Report.SetNumberField("fracturedCollections", FracturedCollections);
Report.SetNumberField("totalLeakedShards", TotalLeakedShards);
Report.SetArrayField("leakingCollections", LeakingActors);

if (TotalLeakedShards > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} overdue GeometryCollection debris shards older than {}s.", TotalLeakedShards, MaxDebrisAgeSeconds);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No debris lifetime leaks detected across {} fractured GeometryCollections.", FracturedCollections);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
