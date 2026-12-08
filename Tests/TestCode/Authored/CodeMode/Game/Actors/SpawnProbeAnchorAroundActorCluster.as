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
GetAllActorsOfClassWithTag(FName("LightingCluster"), ClusterActors);

if (ClusterActors.Num() == 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "No actors found with tag LightingCluster.");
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

	MinBound.X = FMath::Min(MinBound.X, LocalMin.X);
	MinBound.Y = FMath::Min(MinBound.Y, LocalMin.Y);
	MinBound.Z = FMath::Min(MinBound.Z, LocalMin.Z);
	MaxBound.X = FMath::Max(MaxBound.X, LocalMax.X);
	MaxBound.Y = FMath::Max(MaxBound.Y, LocalMax.Y);
	MaxBound.Z = FMath::Max(MaxBound.Z, LocalMax.Z);
}

FVector ClusterCenter = (MinBound + MaxBound) * 0.5;
FVector ClusterExtent = (MaxBound - MinBound) * 0.5;
FVector ScaleVector(
	FMath::Max(ClusterExtent.X / 100.0, 1.0),
	FMath::Max(ClusterExtent.Y / 100.0, 1.0),
	FMath::Max(ClusterExtent.Z / 100.0, 1.0)
);

AActor FramingAnchor = SpawnActor(ATargetPoint::StaticClass(), ClusterCenter, FRotator::ZeroRotator);
if (FramingAnchor == nullptr)
{
	Throw("Failed to spawn cluster framing anchor.");
}

FramingAnchor.SetActorScale3D(ScaleVector);
FramingAnchor.Tags.Add(FName("ClusterBoundsAnchor"));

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

UE_LOGFMT(LogAngelscript, Log, "Spawned framing anchor {} enclosing {} LightingCluster actors.", FramingAnchor.GetActorNameOrLabel(), ClusterActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
