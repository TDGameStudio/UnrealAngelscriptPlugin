/**
 * @version v1
 * @summary Detects replicated Chaos GeometryCollection actors whose active fractured shard counts threaten multiplayer network bandwidth budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosDestruction
 *
 * detect-geometry-collection-replication-bandwidth-spikes
 */
/**
 * @begin detect-geometry-collection-replication-bandwidth-spikes
 * @summary Audits replicated UGeometryCollectionComponent instances for high replicated piece counts and oversized net update frequencies.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for GeometryCollection replication bandwidth audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 ReplicatedCollections = 0;
int32 HighBandwidthCount = 0;
int32 MaxReplicatedPieces = 64;
FJsonArray Spikes;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr || !Actor.GetIsReplicated())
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

		FChaosCollectionReplicationStats RepStats = ChaosDestructionDebug::GetReplicationStats(Geo);
		if (!RepStats.bEnableReplication)
		{
			continue;
		}

		ReplicatedCollections++;
		float32 NetUpdateFreq = Actor.GetNetUpdateFrequency();
		if (RepStats.ReplicatedDynamicPieces > MaxReplicatedPieces || NetUpdateFreq > 60.0f)
		{
			HighBandwidthCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Geo.GetName()));
			Item.SetNumberField("replicatedDynamicPieces", RepStats.ReplicatedDynamicPieces);
			Item.SetNumberField("estimatedBytesPerUpdate", RepStats.EstimatedBytesPerUpdate);
			Item.SetNumberField("netUpdateFrequency", NetUpdateFreq);
			Spikes.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("replicatedCollections", ReplicatedCollections);
Report.SetNumberField("highBandwidthCount", HighBandwidthCount);
Report.SetArrayField("bandwidthSpikes", Spikes);

if (HighBandwidthCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} replicated GeometryCollections exceeding piece or frequency bandwidth budgets.", HighBandwidthCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} replicated GeometryCollections within bandwidth thresholds.", ReplicatedCollections);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
