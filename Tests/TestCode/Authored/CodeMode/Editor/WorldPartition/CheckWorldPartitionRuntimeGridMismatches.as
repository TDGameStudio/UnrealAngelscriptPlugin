/**
 * @version v1
 * @summary Compares actor bounding radii against their World Partition RuntimeGrid assignment to detect grid-tier mismatches.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:WorldPartitionStreaming
 *
 * check-world-partition-runtime-grid-mismatches
 */
/**
 * @begin check-world-partition-runtime-grid-mismatches
 * @summary Reads each loaded AStaticMeshActor's RuntimeGrid property via Reflection::GetEditorPropertyText and flags small props in LargeGrid or huge landmarks in SmallGrid.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for RuntimeGrid mismatch audit.");
}

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

const float64 HugeLandmarkRadiusCm = 2500.0;
const float64 SmallPropRadiusCm = 200.0;
FJsonArray Mismatches;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = MeshActors[Index];
	if (MeshActor == nullptr)
	{
		continue;
	}

	UStaticMeshComponent MeshComp = MeshActor.StaticMeshComponent;
	if (MeshComp == nullptr)
	{
		continue;
	}

	float64 RadiusCm = MeshComp.GetBoundsRadius();
	FString RuntimeGrid;
	CodeMode::Reflection::GetPropertyText(MeshActor.GetPathName(), "RuntimeGrid", RuntimeGrid);

	FString Reason = "";
	if (RadiusCm <= SmallPropRadiusCm && RuntimeGrid.Contains("Large"))
	{
		Reason = "SmallPropAssignedToLargeGrid";
	}
	else if (RadiusCm >= HugeLandmarkRadiusCm && RuntimeGrid.Contains("Small"))
	{
		Reason = "HugeLandmarkAssignedToSmallGrid";
	}

	if (!Reason.IsEmpty())
	{
		FJsonObject Entry;
		Entry.SetStringField("label", MeshActor.GetActorNameOrLabel());
		Entry.SetNumberField("boundsRadiusCm", RadiusCm);
		Entry.SetStringField("runtimeGrid", RuntimeGrid);
		Entry.SetStringField("mismatchReason", Reason);
		Mismatches.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("inspectedActors", MeshActors.Num());
Report.SetNumberField("mismatchCount", Mismatches.Num());
Report.SetArrayField("mismatches", Mismatches);

if (Mismatches.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} World Partition RuntimeGrid tier mismatches across {} static mesh actors.", Mismatches.Num(), MeshActors.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} static mesh actors with zero RuntimeGrid tier mismatches.", MeshActors.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
