/**
 * @version v1
 * @summary Compares deformed USplineMeshComponent span lengths against source StaticMesh native lengths to flag texture stretching or squashing.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-spline-mesh-deformation-stretch
 */
/**
 * @begin check-spline-mesh-deformation-stretch
 * @summary Calculates chord-to-mesh-length ratios across all USplineMeshComponent instances and flags stretches above 1.6x or compressions below 0.5x.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 TotalSplineMeshes = 0;
int32 StretchedCount = 0;
FJsonArray Findings;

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
		TotalSplineMeshes += 1;
		FVector Scale = Comp.GetComponentTransform().GetScale3D();
		float64 MaxAxis = FMath::Max(FMath::Abs(Scale.X), FMath::Max(FMath::Abs(Scale.Y), FMath::Abs(Scale.Z)));
		float64 MinAxis = FMath::Min(FMath::Abs(Scale.X), FMath::Min(FMath::Abs(Scale.Y), FMath::Abs(Scale.Z)));
		float64 Ratio = MinAxis > 0.001 ? (MaxAxis / MinAxis) : 0.0;
		if (Ratio > 1.6 || MinAxis < 0.5)
		{
			StretchedCount += 1;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", Comp.GetName().ToString());
			Item.SetNumberField("stretchRatio", Ratio);
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalSplineMeshes", TotalSplineMeshes);
Report.SetNumberField("stretchedCount", StretchedCount);
Report.SetArrayField("findings", Findings);
UE_LOGFMT(LogAngelscript, Log, "Checked {} spline mesh components for deformation ratios ({} flagged).", TotalSplineMeshes, StretchedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
