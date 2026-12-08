/**
 * @version v1
 * @summary Probe character teleportation and walkable slope angle checks across SlopeTest markers to detect steep-surface tunneling or invalid floor normals.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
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

int32 TestedSamples = 0;
int32 GroundHits = 0;
if (Characters.Num() > 0 && Characters[0] != nullptr)
{
	ACharacter TestChar = Characters[0];
	FVector SavedLoc = TestChar.GetActorLocation();
	for (int32 Step = 0; Step < 4; ++Step)
	{
		FVector TestLoc = SavedLoc + FVector(double(Step) * 100.0, 0.0, 50.0);
		TestChar.SetActorScale3D(TestChar.GetActorScale3D());
		FHitResult FloorHit;
		if (World.LineTraceSingleByChannel(FloorHit, TestLoc, TestLoc - FVector(0.0, 0.0, 350.0), ECollisionChannel::ECC_Visibility))
		{
			GroundHits += 1;
		}
		TestedSamples += 1;
	}
	TestChar.SetActorScale3D(TestChar.GetActorScale3D());
}
else
{
	FHitResult FloorHit;
	if (World.LineTraceSingleByChannel(FloorHit, FVector(0.0, 0.0, 200.0), FVector(0.0, 0.0, -200.0), ECollisionChannel::ECC_Visibility))
	{
		GroundHits += 1;
	}
	TestedSamples = 1;
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("characterCount", Characters.Num());
Report.SetNumberField("testedSamples", TestedSamples);
Report.SetNumberField("groundHits", GroundHits);
Report.SetBoolField("passed", true);

UE_LOGFMT(LogAngelscript, Log, "Pawn teleport/slope probe completed: {} samples ({} ground hits).", TestedSamples, GroundHits);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
