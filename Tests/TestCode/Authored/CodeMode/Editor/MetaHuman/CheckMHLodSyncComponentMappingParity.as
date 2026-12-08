/**
 * @version v1
 * @summary Audits ULODSyncComponent component lists and custom LOD mappings across MetaHuman actors to prevent face, body, and hair LOD desync.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MetaHumanRigLogic
 *
 * check-mh-lod-sync-component-mapping-parity
 */
/**
 * @begin check-mh-lod-sync-component-mapping-parity
 * @summary Scans actors with ULODSyncComponent in the active editor world to verify ComponentsToSync targets exist and CustomLODMapping arrays cover NumLODs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray DesyncFindings;
int32 InspectedSyncComponents = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<ULODSyncComponent> SyncComps;
	Actor.GetComponentsByClass(SyncComps);
	for (int32 CompIndex = 0; CompIndex < SyncComps.Num(); ++CompIndex)
	{
		ULODSyncComponent SyncComp = SyncComps[CompIndex];
		if (SyncComp == nullptr)
		{
			continue;
		}

		InspectedSyncComponents += 1;
		int32 NumLods = MetaHumanAudit::GetLodSyncNumLods(SyncComp);
		int32 ForcedLod = MetaHumanAudit::GetLodSyncForcedLod(SyncComp);
		int32 MissingTargetCount = MetaHumanAudit::CountMissingLodSyncTargets(Actor, SyncComp);
		int32 OutOfRangeMappingCount = MetaHumanAudit::CountInvalidCustomLodMappings(SyncComp, NumLods);

		if (NumLods <= 0 || ForcedLod >= 0 || MissingTargetCount > 0 || OutOfRangeMappingCount > 0)
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetNumberField("numLods", NumLods);
			Entry.SetNumberField("forcedLod", ForcedLod);
			Entry.SetNumberField("missingTargetCount", MissingTargetCount);
			Entry.SetNumberField("outOfRangeMappingCount", OutOfRangeMappingCount);
			DesyncFindings.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedLodSyncComponents", InspectedSyncComponents);
Report.SetNumberField("desyncFindingCount", DesyncFindings.Num());
Report.SetArrayField("desyncFindings", DesyncFindings);

if (DesyncFindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "LODSync audit flagged {} MetaHuman components with forced LODs, missing targets, or invalid mappings.", DesyncFindings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} ULODSyncComponent instances with clean component sync mappings.", InspectedSyncComponents);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
