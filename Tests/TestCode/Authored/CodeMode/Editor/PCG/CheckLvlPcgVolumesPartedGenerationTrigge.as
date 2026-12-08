/**
 * @version v1
 * @summary Audits placed PCG volumes and components in the current editor level for partitioning flags, generation triggers, and oversized unpartitioned bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PCGGraph
 *
 * check-lvl-pcg-volumes-parted-generation-trigge
 */
/**
 * @begin check-lvl-pcg-volumes-parted-generation-trigge
 * @summary Scans UPCGComponent instances in the open world and flags large unpartitioned volumes or GenerateAtRuntime mismatches.
 * @topic CodeMode
 */
float32 MaxUnpartitionedExtentCm = 20000.0f;

UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for PCG volume audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray FlaggedComponents;
int32 AuditedPcgComps = 0;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPCGComponent> PcgComps;
	Actor.GetComponentsByClass(PcgComps);
	for (int32 CompIdx = 0; CompIdx < PcgComps.Num(); ++CompIdx)
	{
		UPCGComponent Comp = PcgComps[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		AuditedPcgComps += 1;
		FBox Bounds = Comp.GetGridBounds();
		FVector Extent = Bounds.GetSize();
		float32 MaxSide = FMath::Max(Extent.X, Extent.Y);
		bool bOversizedUnpartitioned = !Comp.bIsComponentPartitioned && MaxSide > MaxUnpartitionedExtentCm;
		bool bMissingGraph = Comp.GetGraph() == nullptr;

		if (bOversizedUnpartitioned || bMissingGraph)
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetBoolField("isPartitioned", Comp.bIsComponentPartitioned);
			Entry.SetBoolField("missingGraph", bMissingGraph);
			Entry.SetNumberField("maxExtentCm", MaxSide);
			Entry.SetStringField("generationTrigger", PcgAudit::GetGenerationTriggerName(Comp));
			FlaggedComponents.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName());
Report.SetNumberField("auditedPcgComponents", AuditedPcgComps);
Report.SetNumberField("flaggedCount", FlaggedComponents.Num());
Report.SetArrayField("flaggedComponents", FlaggedComponents);

UE_LOGFMT(LogAngelscript, Log, "Audited {} PCG components in {}; flagged {} unpartitioned or misconfigured volumes.", AuditedPcgComps, World.GetName(), FlaggedComponents.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
