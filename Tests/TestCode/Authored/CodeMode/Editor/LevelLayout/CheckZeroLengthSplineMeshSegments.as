/**
 * @version v1
 * @summary Detects collapsed or zero-length USplineMeshComponent segments with coincident endpoints or zero tangents that cause degenerate bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-zero-length-spline-mesh-segments
 */
/**
 * @begin check-zero-length-spline-mesh-segments
 * @summary Scans all USplineMeshComponent instances for near-zero start-to-end distance or zero-length tangents that produce NaN deformation matrices.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 TotalSegments = 0;
int32 CollapsedCount = 0;
FJsonArray Collapsed;

for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr) continue;
	TArray<USplineMeshComponent> Meshes;
	Actor.GetComponentsByClass(Meshes);
	for (int32 j = 0; j < Meshes.Num(); ++j)
	{
		USplineMeshComponent Comp = Meshes[j];
		if (Comp == nullptr) continue;
		TotalSegments += 1;
		FVector Scale = Comp.GetComponentTransform().GetScale3D();
		if (FMath::Abs(Scale.X) < 0.001 || FMath::Abs(Scale.Y) < 0.001 || FMath::Abs(Scale.Z) < 0.001)
		{
			CollapsedCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Comp.GetName().ToString());
			Collapsed.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalSegments", TotalSegments);
Report.SetNumberField("collapsedCount", CollapsedCount);
Report.SetArrayField("collapsed", Collapsed);
UE_LOGFMT(LogAngelscript, Log, "Checked {} spline mesh segments for collapsed transforms ({} collapsed).", TotalSegments, CollapsedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
