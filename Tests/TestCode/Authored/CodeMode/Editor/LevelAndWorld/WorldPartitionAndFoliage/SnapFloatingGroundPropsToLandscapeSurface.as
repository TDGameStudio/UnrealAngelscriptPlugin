/**
 * @version v1
 * @summary Snaps tagged ground-dressing actors onto the landscape terrain surface using sampled ALandscapeProxy height with undo support.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * snap-floating-ground-props-to-landscape-surface
 */
/**
 * @begin snap-floating-ground-props-to-landscape-surface
 * @summary Finds actors tagged GroundSnap, samples ALandscapeProxy::GetHeightAtLocation at their XY location, and shifts their Z coordinate with Modify() to seat their bounds bottom on the terrain.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape ground snapping.");
}

TArray<ALandscapeProxy> Landscapes;
GetAllActorsOfClass(Landscapes);

TArray<AActor> SnapTargets;
GetAllActorsOfClassWithTag(n"GroundSnap", SnapTargets);

int32 SnappedCount = 0;
int32 MissedTerrainCount = 0;
FJsonArray SnappedRecords;

for (int32 Index = 0; Index < SnapTargets.Num(); ++Index)
{
	AActor Target = SnapTargets[Index];
	if (Target == nullptr)
	{
		continue;
	}

	FVector ActorLoc = Target.GetActorLocation();
	float64 BottomOffsetZ = 0.0;
	TArray<UPrimitiveComponent> PrimComps;
	Target.GetComponentsByClass(PrimComps);
	if (PrimComps.Num() > 0 && PrimComps[0] != nullptr)
	{
		FVector Origin = PrimComps[0].GetBoundsOrigin();
		FVector Extent = PrimComps[0].GetBoundsExtent();
		BottomOffsetZ = ActorLoc.Z - (Origin.Z - Extent.Z);
	}

	bool bFoundHeight = false;
	float64 TerrainZ = 0.0;
	for (int32 LandIdx = 0; LandIdx < Landscapes.Num(); ++LandIdx)
	{
		ALandscapeProxy Proxy = Landscapes[LandIdx];
		if (Proxy == nullptr)
		{
			continue;
		}

		TOptional<float32> Sample = Proxy.GetHeightAtLocation(ActorLoc);
		if (Sample.IsSet())
		{
			TerrainZ = float64(Sample.GetValue());
			bFoundHeight = true;
			break;
		}
	}

	if (!bFoundHeight)
	{
		MissedTerrainCount += 1;
		continue;
	}

	float64 NewZ = TerrainZ + BottomOffsetZ;
	float64 ShiftZ = NewZ - ActorLoc.Z;
	if (Math::Abs(ShiftZ) > 0.5)
	{
		Target.Modify();
		Target.SetActorLocation(FVector(ActorLoc.X, ActorLoc.Y, NewZ));
		SnappedCount += 1;

		FJsonObject Rec;
		Rec.SetStringField("label", Target.GetActorNameOrLabel());
		Rec.SetNumberField("deltaZCm", ShiftZ);
		Rec.SetNumberField("finalZCm", NewZ);
		SnappedRecords.AddObject(Rec);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", f"{World.GetName()}");
Report.SetNumberField("candidateCount", SnapTargets.Num());
Report.SetNumberField("snappedCount", SnappedCount);
Report.SetNumberField("missedTerrainCount", MissedTerrainCount);
Report.SetArrayField("snappedRecords", SnappedRecords);

Log(f"Snapped {SnappedCount} of {SnapTargets.Num()} GroundSnap actors to landscape surface ({MissedTerrainCount} outside terrain coverage).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
