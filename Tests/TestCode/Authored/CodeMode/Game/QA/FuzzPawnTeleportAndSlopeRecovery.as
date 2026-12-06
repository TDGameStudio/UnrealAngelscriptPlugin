/**
 * @version v1
 * @summary Probe character teleportation and walkable slope angle checks across SlopeTest markers to detect steep-surface tunneling or invalid floor normals.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:MovementFuzz
 *
 * fuzz-pawn-teleport-and-slope-recovery
 */
/**
 * @begin fuzz-pawn-teleport-and-slope-recovery
 * @summary Teleports a character across SlopeTest actors, traces downward floor normals against walkable floor angle limits, and verifies safe recovery.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for pawn slope recovery fuzzing.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(Characters);
if (Characters.Num() == 0 || Characters[0] == nullptr || Characters[0].CharacterMovement == nullptr)
{
	Throw("No ACharacter with UCharacterMovementComponent available for slope recovery test.");
}

ACharacter TestChar = Characters[0];
UCharacterMovementComponent MoveComp = TestChar.CharacterMovement;
FVector SavedLoc = TestChar.GetActorLocation();
float WalkableAngleDeg = MoveComp.GetWalkableFloorAngle();
double MinWalkableNormalZ = Math::Cos(Math::DegreesToRadians(WalkableAngleDeg));

TArray<AActor> SlopeMarkers;
GetAllActorsOfClassWithTag(n"SlopeTest", SlopeMarkers);

FJsonArray Samples;
int32 SteepSlopeCount = 0;
int32 NoFloorCount = 0;

for (int32 Idx = 0; Idx < SlopeMarkers.Num(); ++Idx)
{
	AActor Marker = SlopeMarkers[Idx];
	if (Marker == nullptr)
	{
		continue;
	}

	FVector TestLoc = Marker.GetActorLocation() + FVector(0.0, 0.0, 90.0);
	TestChar.SetActorLocation(TestLoc, false, true);

	FHitResult FloorHit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(TestChar);
	Params.AddIgnoredActor(Marker);
	bool bHit = System::LineTraceSingleByChannel(FloorHit, TestLoc, TestLoc - FVector(0.0, 0.0, 350.0), ECollisionChannel::ECC_WorldStatic, Params);

	bool bWalkable = false;
	double NormalZ = 0.0;
	if (bHit)
	{
		NormalZ = FloorHit.ImpactNormal.Z;
		bWalkable = (NormalZ >= MinWalkableNormalZ);
		if (!bWalkable)
		{
			SteepSlopeCount += 1;
		}
	}
	else
	{
		NoFloorCount += 1;
	}

	FJsonObject Sample;
	Sample.SetStringField("marker", Marker.GetActorNameOrLabel());
	Sample.SetBoolField("hitFloor", bHit);
	Sample.SetNumberField("floorNormalZ", NormalZ);
	Sample.SetBoolField("walkable", bWalkable);
	Samples.AddObject(Sample);
}

TestChar.SetActorLocation(SavedLoc, false, true);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("walkableFloorAngleDeg", WalkableAngleDeg);
Report.SetNumberField("slopeMarkerCount", SlopeMarkers.Num());
Report.SetNumberField("steepSlopeCount", SteepSlopeCount);
Report.SetNumberField("noFloorCount", NoFloorCount);
Report.SetArrayField("samples", Samples);

Log(f"Slope recovery fuzz probed {SlopeMarkers.Num()} markers ({SteepSlopeCount} steep, {NoFloorCount} missing floor).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
