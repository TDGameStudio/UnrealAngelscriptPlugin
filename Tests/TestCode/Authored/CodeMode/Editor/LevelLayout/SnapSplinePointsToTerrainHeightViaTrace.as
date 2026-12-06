/**
 * @version v1
 * @summary Snaps tagged terrain-hugging spline control points vertically onto underlying ground geometry with a configurable clearance offset.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * snap-spline-points-to-terrain-height-via-trace
 */
/**
 * @begin snap-spline-points-to-terrain-height-via-trace
 * @summary Traces downward from each control point on TerrainHugSpline actors, updates point Z height with clearance offset, calls UpdateSpline, and logs max vertical shift.
 * @topic CodeMode
 */
const float64 ClearanceOffsetCm = 5.0;
const float64 TraceHalfHeightCm = 5000.0;

TArray<AActor> SplineActors;
GetAllActorsOfClassWithTag(n"TerrainHugSpline", SplineActors);

int32 UpdatedSplines = 0;
int32 SnappedPoints = 0;
int32 MissedTraces = 0;
FJsonArray SnapResults;

for (int32 ActorIdx = 0; ActorIdx < SplineActors.Num(); ++ActorIdx)
{
	AActor Actor = SplineActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USplineComponent> Splines;
	Actor.GetComponentsByClass(Splines);

	FCollisionQueryParams QueryParams;
	QueryParams.AddIgnoredActor(Actor);

	for (int32 CompIdx = 0; CompIdx < Splines.Num(); ++CompIdx)
	{
		USplineComponent Spline = Splines[CompIdx];
		if (Spline == nullptr)
		{
			continue;
		}

		int32 NumPoints = Spline.GetNumberOfSplinePoints();
		float64 MaxDeltaZ = 0.0;
		int32 CompSnapped = 0;

		Actor.Modify();
		Spline.Modify();

		for (int32 PtIdx = 0; PtIdx < NumPoints; ++PtIdx)
		{
			FVector WorldPos = Spline.GetLocationAtSplinePoint(PtIdx, ESplineCoordinateSpace::World);
			FVector TraceStart = WorldPos + FVector(0.0, 0.0, TraceHalfHeightCm);
			FVector TraceEnd = WorldPos - FVector(0.0, 0.0, TraceHalfHeightCm);

			FHitResult Hit;
			bool bHit = System::LineTraceSingleByChannel(Hit, TraceStart, TraceEnd, ECollisionChannel::ECC_Visibility, QueryParams);
			if (!bHit)
			{
				MissedTraces += 1;
				continue;
			}

			FVector SnappedPos = FVector(WorldPos.X, WorldPos.Y, Hit.ImpactPoint.Z + ClearanceOffsetCm);
			float64 DeltaZ = Math::Abs(SnappedPos.Z - WorldPos.Z);
			if (DeltaZ > MaxDeltaZ)
			{
				MaxDeltaZ = DeltaZ;
			}

			Spline.SetLocationAtSplinePoint(PtIdx, SnappedPos, ESplineCoordinateSpace::World, false);
			CompSnapped += 1;
			SnappedPoints += 1;
		}

		if (CompSnapped > 0)
		{
			Spline.UpdateSpline();
			UpdatedSplines += 1;

			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", f"{Spline.GetName()}");
			Entry.SetNumberField("snappedPoints", CompSnapped);
			Entry.SetNumberField("maxVerticalShiftCm", MaxDeltaZ);
			SnapResults.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("candidateActors", SplineActors.Num());
Report.SetNumberField("updatedSplines", UpdatedSplines);
Report.SetNumberField("totalSnappedPoints", SnappedPoints);
Report.SetNumberField("missedTraces", MissedTraces);
Report.SetArrayField("snapResults", SnapResults);

Log(f"Snapped {SnappedPoints} spline points across {UpdatedSplines} terrain-hugging splines ({MissedTraces} traces missed).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
