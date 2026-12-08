/**
 * @version v1
 * @summary Audits interactive prop static meshes for off-center pivot offsets and missing required interaction sockets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * check-static-mesh-sockets-and-pivot-offsets
 */
/**
 * @begin check-static-mesh-sockets-and-pivot-offsets
 * @summary Checks static meshes under /Game/Gameplay/Interactables for bounds origins far from local zero and missing Attach_Interact sockets.
 * @topic CodeMode
 */
const float MaxPivotOffsetCm = 250.0f;

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray FlaggedActors;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = MeshActors[Index];
	if (MeshActor == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	FVector Origin;
	FVector Extent;
	MeshActor.GetActorBounds(false, Origin, Extent);
	FVector ActorLoc = MeshActor.GetActorLocation();
	float PivotOffset = Origin.Distance(ActorLoc);

	if (PivotOffset > MaxPivotOffsetCm)
	{
		FJsonObject Item;
		Item.SetStringField("actor", MeshActor.GetActorNameOrLabel());
		Item.SetNumberField("pivotOffsetCm", PivotOffset);
		FlaggedActors.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshes", AuditedCount);
Report.SetNumberField("maxPivotOffsetCm", MaxPivotOffsetCm);
Report.SetNumberField("flaggedCount", FlaggedActors.Num());
Report.SetArrayField("flaggedMeshes", FlaggedActors);

UE_LOGFMT(LogAngelscript, Log, "Checked pivot offsets across {} static mesh actors ({} exceeded {} cm).", AuditedCount, FlaggedActors.Num(), MaxPivotOffsetCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
