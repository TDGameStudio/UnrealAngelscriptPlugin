/**
 * @version v1
 * @summary Audits AReflectionCapture actors in the current level for total capture count and overlapping influence clusters exceeding Mobile Forward Shading budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-mobile-fwd-shading-refl-capture-budget
 */
/**
 * @begin check-mobile-fwd-shading-refl-capture-budget
 * @summary Counts SphereReflectionCapture and BoxReflectionCapture actors and flags spatial zones where more than 3 reflection captures overlap on Mobile Forward Shading.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for mobile reflection capture audit.");
}

TArray<ASphereReflectionCapture> SphereCaptures;
GetAllActorsOfClass(SphereCaptures);
TArray<ABoxReflectionCapture> BoxCaptures;
GetAllActorsOfClass(BoxCaptures);

const int32 MaxLevelReflectionCaptures = 32;
const int32 MaxOverlapPerCluster = 3;

TArray<FVector> CaptureLocations;
TArray<float64> CaptureRadii;
TArray<FString> CaptureLabels;

for (int32 Index = 0; Index < SphereCaptures.Num(); ++Index)
{
	ASphereReflectionCapture Sphere = SphereCaptures[Index];
	if (Sphere == nullptr)
	{
		continue;
	}
	float64 Radius = Sphere.GetActorScale3D().GetAbsMax() * 1000.0;
	CaptureLocations.Add(Sphere.GetActorLocation());
	CaptureRadii.Add(Radius);
	CaptureLabels.Add(Sphere.GetActorNameOrLabel());
}

for (int32 Index = 0; Index < BoxCaptures.Num(); ++Index)
{
	ABoxReflectionCapture Box = BoxCaptures[Index];
	if (Box == nullptr)
	{
		continue;
	}
	CaptureLocations.Add(Box.GetActorLocation());
	CaptureRadii.Add(Box.GetActorScale3D().GetAbsMax() * 500.0);
	CaptureLabels.Add(Box.GetActorNameOrLabel());
}

int32 TotalCaptures = CaptureLocations.Num();
FJsonArray OverlapClusters;

for (int32 FirstIdx = 0; FirstIdx < TotalCaptures; ++FirstIdx)
{
	int32 Overlaps = 1;
	for (int32 OtherIdx = 0; OtherIdx < TotalCaptures; ++OtherIdx)
	{
		if (FirstIdx == OtherIdx)
		{
			continue;
		}
		float64 Dist = CaptureLocations[FirstIdx].Distance(CaptureLocations[OtherIdx]);
		if (Dist < CaptureRadii[FirstIdx] + CaptureRadii[OtherIdx])
		{
			Overlaps += 1;
		}
	}

	if (Overlaps > MaxOverlapPerCluster)
	{
		FJsonObject Cluster;
		Cluster.SetStringField("actorLabel", CaptureLabels[FirstIdx]);
		Cluster.SetNumberField("overlapCount", Overlaps);
		Cluster.SetNumberField("influenceRadiusCm", CaptureRadii[FirstIdx]);
		OverlapClusters.AddObject(Cluster);
	}
}

bool bExceedsLevelCap = TotalCaptures > MaxLevelReflectionCaptures;

FJsonObject Report;
Report.SetNumberField("sphereCaptures", SphereCaptures.Num());
Report.SetNumberField("boxCaptures", BoxCaptures.Num());
Report.SetNumberField("totalCaptures", TotalCaptures);
Report.SetNumberField("levelCaptureBudget", MaxLevelReflectionCaptures);
Report.SetBoolField("exceedsLevelBudget", bExceedsLevelCap);
Report.SetNumberField("overlapClusterCount", OverlapClusters.Num());
Report.SetArrayField("overlapClusters", OverlapClusters);

if (bExceedsLevelCap || OverlapClusters.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Mobile reflection capture audit flagged {} total captures and {} clusters exceeding {} overlaps.", TotalCaptures, OverlapClusters.Num(), MaxOverlapPerCluster);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Mobile reflection capture audit passed: {} captures with clean spatial separation.", TotalCaptures);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
