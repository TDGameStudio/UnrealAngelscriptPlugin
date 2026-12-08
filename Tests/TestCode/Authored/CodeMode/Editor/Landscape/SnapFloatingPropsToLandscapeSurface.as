/**
 * @version v1
 * @summary Snaps tagged ground-dressing actors onto the landscape terrain surface using sampled ALandscapeProxy height with undo support.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * snap-floating-props-to-landscape-surface
 */
/**
 * @begin snap-floating-props-to-landscape-surface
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
GetAllActorsOfClassWithTag(FName("GroundSnap"), SnapTargets);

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
	FVector Origin;
	FVector Extent;
	Target.GetActorBounds(false, Origin, Extent);
	float64 BottomOffsetZ = ActorLoc.Z - (Origin.Z - Extent.Z);

	FHitResult GroundHit;
	FCollisionQueryParams TraceParams;
	TraceParams.AddIgnoredActor(Target);
	FVector TraceStart = FVector(ActorLoc.X, ActorLoc.Y, ActorLoc.Z + Extent.Z + 500.0);
	FVector TraceEnd = FVector(ActorLoc.X, ActorLoc.Y, ActorLoc.Z - 5000.0);
	bool bFoundHeight = World.LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECollisionChannel::ECC_Visibility, TraceParams);
	float64 TerrainZ = bFoundHeight ? GroundHit.ImpactPoint.Z : 0.0;

	if (!bFoundHeight)
	{
		MissedTerrainCount += 1;
		continue;
	}

	float64 NewZ = TerrainZ + BottomOffsetZ;
	float64 ShiftZ = NewZ - ActorLoc.Z;
	if (FMath::Abs(ShiftZ) > 0.5)
	{
		USceneComponent Root = Target.GetRootComponent();
		if (Root == nullptr)
		{
			continue;
		}
		CodeMode::Editor::Modify(Target);
		CodeMode::Editor::Modify(Root);
		FHitResult SweepHit;
		Root.SetWorldLocation(FVector(ActorLoc.X, ActorLoc.Y, NewZ), false, SweepHit, true);
		SnappedCount += 1;

		FJsonObject Rec;
		Rec.SetStringField("label", Target.GetActorNameOrLabel());
		Rec.SetNumberField("deltaZCm", ShiftZ);
		Rec.SetNumberField("finalZCm", NewZ);
		SnappedRecords.AddObject(Rec);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("candidateCount", SnapTargets.Num());
Report.SetNumberField("snappedCount", SnappedCount);
Report.SetNumberField("missedTerrainCount", MissedTerrainCount);
Report.SetArrayField("snappedRecords", SnappedRecords);

UE_LOGFMT(LogAngelscript, Log, "Snapped {} of {} GroundSnap actors to landscape surface ({} outside terrain coverage).", SnappedCount, SnapTargets.Num(), MissedTerrainCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
