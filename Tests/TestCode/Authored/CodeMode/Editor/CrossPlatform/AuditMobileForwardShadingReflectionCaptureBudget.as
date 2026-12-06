/**
 * @version v1
 * @summary Audits AReflectionCapture actors in the current level for total capture count and overlapping influence clusters exceeding Mobile Forward Shading budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-mobile-forward-shading-reflection-capture-budget
 */
/**
 * @begin audit-mobile-forward-shading-reflection-capture-budget
 * @summary Counts SphereReflectionCapture and BoxReflectionCapture actors and flags spatial zones where more than 3 reflection captures overlap on Mobile Forward Shading.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for mobile reflection capture audit.");
}

TArray<AActor> SphereCaptures;
GetAllActorsOfClass(ASphereReflectionCapture::StaticClass(), SphereCaptures);
TArray<AActor> BoxCaptures;
GetAllActorsOfClass(ABoxReflectionCapture::StaticClass(), BoxCaptures);

const int32 MaxLevelReflectionCaptures = 32;
const int32 MaxOverlapPerCluster = 3;

TArray<FVector> CaptureLocations;
TArray<float64> CaptureRadii;
TArray<FString> CaptureLabels;

for (int32 Index = 0; Index < SphereCaptures.Num(); ++Index)
{
	ASphereReflectionCapture Sphere = Cast<ASphereReflectionCapture>(SphereCaptures[Index]);
	if (Sphere == nullptr)
	{
		continue;
	}
	TArray<USphereReflectionCaptureComponent> Comps;
	Sphere.GetComponentsByClass(USphereReflectionCaptureComponent::StaticClass(), Comps);
	float64 Radius = Comps.Num() > 0 ? float64(Comps[0].InfluenceRadius) : 1000.0;
	CaptureLocations.Add(Sphere.GetActorLocation());
	CaptureRadii.Add(Radius);
	CaptureLabels.Add(Sphere.GetActorNameOrLabel());
}

for (int32 Index = 0; Index < BoxCaptures.Num(); ++Index)
{
	ABoxReflectionCapture Box = Cast<ABoxReflectionCapture>(BoxCaptures[Index]);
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
	Warning(f"Mobile reflection capture audit flagged {TotalCaptures} total captures and {OverlapClusters.Num()} clusters exceeding {MaxOverlapPerCluster} overlaps.");
}
else
{
	Log(f"Mobile reflection capture audit passed: {TotalCaptures} captures with clean spatial separation.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
