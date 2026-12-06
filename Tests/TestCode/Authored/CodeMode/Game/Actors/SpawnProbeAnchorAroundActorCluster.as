/**
 * @version v1
 * @summary Computes the aggregate bounding box of a tagged actor cluster and spawns a centered framing anchor sized to enclose it.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * spawn-probe-anchor-around-actor-cluster
 */
/**
 * @begin spawn-probe-anchor-around-actor-cluster
 * @summary Aggregates world bounds across all LightingCluster tagged actors and spawns a centered ATargetPoint scaled to the cluster half-extents.
 * @topic CodeMode
 */
TArray<AActor> ClusterActors;
GetAllActorsOfClassWithTag(n"LightingCluster", ClusterActors);

if (ClusterActors.Num() == 0)
{
	Warning("No actors found with tag LightingCluster.");
	FJsonObject EmptyReport;
	EmptyReport.SetBoolField("spawned", false);
	EmptyReport.SetNumberField("clusterActorCount", 0);
	CodeMode::SetResultJson(EmptyReport.SaveToString(false));
	return;
}

FVector MinBound(1e12, 1e12, 1e12);
FVector MaxBound(-1e12, -1e12, -1e12);

for (int32 Index = 0; Index < ClusterActors.Num(); ++Index)
{
	AActor Member = ClusterActors[Index];
	if (Member == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Member.GetActorBounds(false, Origin, Extent);
	FVector LocalMin = Origin - Extent;
	FVector LocalMax = Origin + Extent;

	MinBound.X = Math::Min(MinBound.X, LocalMin.X);
	MinBound.Y = Math::Min(MinBound.Y, LocalMin.Y);
	MinBound.Z = Math::Min(MinBound.Z, LocalMin.Z);
	MaxBound.X = Math::Max(MaxBound.X, LocalMax.X);
	MaxBound.Y = Math::Max(MaxBound.Y, LocalMax.Y);
	MaxBound.Z = Math::Max(MaxBound.Z, LocalMax.Z);
}

FVector ClusterCenter = (MinBound + MaxBound) * 0.5;
FVector ClusterExtent = (MaxBound - MinBound) * 0.5;
FVector ScaleVector(
	Math::Max(ClusterExtent.X / 100.0, 1.0),
	Math::Max(ClusterExtent.Y / 100.0, 1.0),
	Math::Max(ClusterExtent.Z / 100.0, 1.0)
);

AActor FramingAnchor = SpawnActor(ATargetPoint::StaticClass(), ClusterCenter, FRotator::ZeroRotator);
if (FramingAnchor == nullptr)
{
	Throw("Failed to spawn cluster framing anchor.");
}

FramingAnchor.SetActorScale3D(ScaleVector);
FramingAnchor.Tags.Add(n"ClusterBoundsAnchor");

FJsonObject Report;
Report.SetBoolField("spawned", true);
Report.SetStringField("anchor", FramingAnchor.GetActorNameOrLabel());
Report.SetNumberField("clusterActorCount", ClusterActors.Num());
Report.SetNumberField("centerX", ClusterCenter.X);
Report.SetNumberField("centerY", ClusterCenter.Y);
Report.SetNumberField("centerZ", ClusterCenter.Z);
Report.SetNumberField("extentX", ClusterExtent.X);
Report.SetNumberField("extentY", ClusterExtent.Y);
Report.SetNumberField("extentZ", ClusterExtent.Z);

Log(f"Spawned framing anchor {FramingAnchor.GetActorNameOrLabel()} enclosing {ClusterActors.Num()} LightingCluster actors.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
