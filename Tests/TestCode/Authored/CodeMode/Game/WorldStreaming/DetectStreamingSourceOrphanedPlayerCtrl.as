/**
 * @version v1
 * @summary Detects active UWorldPartitionStreamingSourceComponent instances on hidden or unpossessed actors far from any player controller focal point.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:WorldPartitionStreaming
 *
 * detect-streaming-source-orphaned-player-ctrl
 */
/**
 * @begin detect-streaming-source-orphaned-player-ctrl
 * @summary Cross-references enabled streaming source components against active APlayerController focal locations to flag orphaned streaming budgets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for orphaned streaming source detection.");
}

const float64 MaxDistanceFromPlayerCm = 40000.0;
TArray<APlayerController> PlayerControllers;
GetAllActorsOfClass(PlayerControllers);

TArray<FVector> PlayerLocations;
for (int32 PcIdx = 0; PcIdx < PlayerControllers.Num(); ++PcIdx)
{
	APlayerController Pc = PlayerControllers[PcIdx];
	if (Pc == nullptr)
	{
		continue;
	}
	APawn ControlledPawn = Pc.GetPawn();
	if (ControlledPawn != nullptr)
	{
		PlayerLocations.Add(ControlledPawn.GetActorLocation());
	}
	else
	{
		PlayerLocations.Add(Pc.GetActorLocation());
	}
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 EnabledSources = 0;
int32 OrphanedSources = 0;
FJsonArray Orphans;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UWorldPartitionStreamingSourceComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0)
	{
		continue;
	}

	FVector ActorLoc = Actor.GetActorLocation();
	float64 NearestPlayerDist = 1.0e12;
	for (int32 LocIdx = 0; LocIdx < PlayerLocations.Num(); ++LocIdx)
	{
		float64 Dist = (ActorLoc - PlayerLocations[LocIdx]).Size();
		if (Dist < NearestPlayerDist)
		{
			NearestPlayerDist = Dist;
		}
	}

	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		UWorldPartitionStreamingSourceComponent Comp = Comps[CompIdx];
		if (Comp == nullptr || !Comp.IsActive())
		{
			continue;
		}

		EnabledSources += 1;
		bool bHiddenOwner = Actor.IsHidden();
		bool bTooFar = PlayerLocations.Num() > 0 && NearestPlayerDist > MaxDistanceFromPlayerCm;
		if (bHiddenOwner || bTooFar)
		{
			OrphanedSources += 1;
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", FString::Format("{}", Comp.GetName()));
			Entry.SetBoolField("ownerIsHidden", bHiddenOwner);
			Entry.SetNumberField("nearestPlayerDistCm", PlayerLocations.Num() > 0 ? NearestPlayerDist : -1.0);
			Orphans.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("playerControllerCount", PlayerControllers.Num());
Report.SetNumberField("enabledStreamingSources", EnabledSources);
Report.SetNumberField("orphanedStreamingSources", OrphanedSources);
Report.SetArrayField("orphans", Orphans);

UE_LOGFMT(LogAngelscript, Log, "Orphaned streaming source audit: {} of {} active sources are hidden or far from any player.", OrphanedSources, EnabledSources);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
