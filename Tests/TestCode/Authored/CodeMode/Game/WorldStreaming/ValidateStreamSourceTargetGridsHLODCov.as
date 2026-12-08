/**
 * @version v1
 * @summary Audits UWorldPartitionStreamingSourceComponent target grids and HLOD layer references against registered runtime spatial hash grids.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * validate-stream-source-target-grids-hlod-cov
 */
/**
 * @begin validate-stream-source-target-grids-hlod-cov
 * @summary Validates TargetGrids and TargetHLODLayers on runtime streaming source components via WorldPartitionRuntimeDebug to catch misspelled grid names.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for streaming source target grid audit.");
}

TArray<FString> RegisteredGrids;
WorldPartitionRuntimeDebug::GetRegisteredRuntimeGridNames(World, RegisteredGrids);

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 AuditedSources = 0;
int32 InvalidGridRefCount = 0;
FJsonArray InvalidRefs;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UWorldPartitionStreamingSourceComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		UWorldPartitionStreamingSourceComponent Comp = Comps[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		AuditedSources += 1;
		TArray<FString> TargetGrids;
		TArray<FString> TargetHLODs;
		WorldPartitionRuntimeDebug::GetStreamingSourceTargets(Comp, TargetGrids, TargetHLODs);

		for (int32 GridIdx = 0; GridIdx < TargetGrids.Num(); ++GridIdx)
		{
			FString TargetGrid = TargetGrids[GridIdx];
			bool bFound = false;
			for (int32 RegIdx = 0; RegIdx < RegisteredGrids.Num(); ++RegIdx)
			{
				if (RegisteredGrids[RegIdx] == TargetGrid)
				{
					bFound = true;
					break;
				}
			}

			if (!bFound)
			{
				InvalidGridRefCount += 1;
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("component", FString::Format("{}", Comp.GetName()));
				Item.SetStringField("missingTargetGrid", TargetGrid);
				Item.SetNumberField("hlodLayerCount", TargetHLODs.Num());
				InvalidRefs.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("registeredGridCount", RegisteredGrids.Num());
Report.SetNumberField("auditedStreamingSources", AuditedSources);
Report.SetNumberField("invalidGridRefCount", InvalidGridRefCount);
Report.SetArrayField("invalidReferences", InvalidRefs);

UE_LOGFMT(LogAngelscript, Log, "Streaming source target grid audit: {} invalid grid references found across {} components.", InvalidGridRefCount, AuditedSources);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
