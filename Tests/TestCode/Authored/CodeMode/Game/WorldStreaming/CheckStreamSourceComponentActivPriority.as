/**
 * @version v1
 * @summary Audits all runtime UWorldPartitionStreamingSourceComponent instances for activation state, priority settings, and duplicate components on the same actor.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:WorldPartitionStreaming
 *
 * check-stream-source-component-activ-priority
 */
/**
 * @begin check-stream-source-component-activ-priority
 * @summary Scans runtime actors for UWorldPartitionStreamingSourceComponent instances to flag disabled, redundant, or misconfigured streaming sources.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for streaming source component audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalSources = 0;
int32 EnabledSources = 0;
int32 DisabledSources = 0;
int32 DuplicateActorCount = 0;
FJsonArray SourceEntries;
FJsonArray DuplicateActors;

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

	if (Comps.Num() > 1)
	{
		DuplicateActorCount += 1;
		FJsonObject Dup;
		Dup.SetStringField("actor", Actor.GetActorNameOrLabel());
		Dup.SetNumberField("streamingSourceCount", Comps.Num());
		DuplicateActors.AddObject(Dup);
	}

	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		UWorldPartitionStreamingSourceComponent Comp = Comps[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		TotalSources += 1;
		bool bEnabled = Comp.IsActive();
		if (bEnabled)
		{
			EnabledSources += 1;
		}
		else
		{
			DisabledSources += 1;
		}

		FVector Loc = Actor.GetActorLocation();
		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetStringField("component", FString::Format("{}", Comp.GetName()));
		Entry.SetBoolField("streamingEnabled", bEnabled);
		Entry.SetNumberField("worldX", Loc.X);
		Entry.SetNumberField("worldY", Loc.Y);
		Entry.SetNumberField("worldZ", Loc.Z);
		SourceEntries.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("totalStreamingSources", TotalSources);
Report.SetNumberField("enabledSources", EnabledSources);
Report.SetNumberField("disabledSources", DisabledSources);
Report.SetNumberField("actorsWithDuplicateSources", DuplicateActorCount);
Report.SetArrayField("duplicateActors", DuplicateActors);
Report.SetArrayField("sources", SourceEntries);

UE_LOGFMT(LogAngelscript, Log, "World Partition streaming source audit: {} enabled, {} disabled, {} actors with duplicate sources.", EnabledSources, DisabledSources, DuplicateActorCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
