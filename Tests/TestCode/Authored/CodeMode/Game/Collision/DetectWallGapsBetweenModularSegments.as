/**
 * @version v1
 * @summary Detects unintended seams and light-leak gaps along the edges of modular wall segments using perpendicular traces.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-wall-gaps-between-modular-segments
 */
/**
 * @begin detect-wall-gaps-between-modular-segments
 * @summary Fires perpendicular visibility rays just past both horizontal edges of ModularWall actors to detect missing adjacent wall coverage.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for modular wall gap detection.");
}

TArray<AActor> WallSegments;
GetAllActorsOfClassWithTag(FName("ModularWall"), WallSegments);

const float64 SeamProbeOffset = 3.0;
const float64 RayHalfDepth = 80.0;
int32 OpenSeamCount = 0;
int32 SealedEdgeCount = 0;
FJsonArray GapLocations;

for (int32 Index = 0; Index < WallSegments.Num(); ++Index)
{
	AActor Wall = WallSegments[Index];
	if (Wall == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Wall.GetComponentsByClass(Prims);
	if (Prims.Num() == 0 || Prims[0] == nullptr)
	{
		continue;
	}

	FVector Origin = Prims[0].GetBoundsOrigin();
	FVector Extent = Prims[0].GetBoundsExtent();
	FRotator WallRot = Wall.GetActorRotation();
	FVector Forward = WallRot.Vector().GetSafeNormal();
	FVector Right = (FVector::UpVector).CrossProduct(Forward).GetSafeNormal();

	float64 HalfWidth = Extent.Y > Extent.X ? Extent.Y : Extent.X;
	for (int32 Side = -1; Side <= 1; Side += 2)
	{
		FVector EdgePoint = Origin + Right * (float64(Side) * (HalfWidth + SeamProbeOffset));
		FVector Start = EdgePoint - Forward * RayHalfDepth;
		FVector End = EdgePoint + Forward * RayHalfDepth;

		FCollisionQueryParams Params;
		Params.AddIgnoredActor(Wall);

		FHitResult Hit;
		bool bSealed = World.LineTraceSingleByChannel(
			Hit,
			Start,
			End,
			ECollisionChannel::ECC_Visibility,
			Params
		);

		if (bSealed)
		{
			SealedEdgeCount += 1;
		}
		else
		{
			OpenSeamCount += 1;
			FJsonObject Seam;
			Seam.SetStringField("wall", Wall.GetActorNameOrLabel());
			Seam.SetStringField("side", Side < 0 ? "Left" : "Right");
			Seam.SetNumberField("x", EdgePoint.X);
			Seam.SetNumberField("y", EdgePoint.Y);
			Seam.SetNumberField("z", EdgePoint.Z);
			GapLocations.AddObject(Seam);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("wallSegmentsChecked", WallSegments.Num());
Report.SetNumberField("sealedEdges", SealedEdgeCount);
Report.SetNumberField("openSeamsDetected", OpenSeamCount);
Report.SetArrayField("gapLocations", GapLocations);

if (OpenSeamCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} open seams adjacent to modular wall edges.", OpenSeamCount);
}
UE_LOGFMT(LogAngelscript, Log, "Modular wall gap audit complete: {} sealed edges, {} open seams.", SealedEdgeCount, OpenSeamCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
