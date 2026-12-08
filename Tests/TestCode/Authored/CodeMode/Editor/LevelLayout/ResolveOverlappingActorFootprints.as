/**
 * @version v1
 * @summary Detects pairwise horizontal footprint overlaps among tagged props and nudges them apart to satisfy minimum clearance.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * resolve-overlapping-actor-footprints
 */
/**
 * @begin resolve-overlapping-actor-footprints
 * @summary Runs iterative XY separation passes across SpawnableProp actors whenever two actors are closer than their combined bounding radii.
 * @topic CodeMode
 */
TArray<AActor> Props;
GetAllActorsOfClassWithTag(FName("SpawnableProp"), Props);

float64 ExtraClearanceCm = 20.0;
int32 MaxPasses = 6;
int32 TotalNudges = 0;
int32 PassesRun = 0;

for (int32 Pass = 0; Pass < MaxPasses; ++Pass)
{
	PassesRun += 1;
	bool bAnyOverlap = false;

	for (int32 FirstIdx = 0; FirstIdx < Props.Num(); ++FirstIdx)
	{
		AActor ActorA = Props[FirstIdx];
		if (ActorA == nullptr)
		{
			continue;
		}

		FVector OriginA;
		FVector ExtentA;
		ActorA.GetActorBounds(false, OriginA, ExtentA);
		float64 RadiusA = FMath::Max(ExtentA.X, ExtentA.Y);

		for (int32 SecondIdx = FirstIdx + 1; SecondIdx < Props.Num(); ++SecondIdx)
		{
			AActor ActorB = Props[SecondIdx];
			if (ActorB == nullptr)
			{
				continue;
			}

			FVector OriginB;
			FVector ExtentB;
			ActorB.GetActorBounds(false, OriginB, ExtentB);
			float64 RadiusB = FMath::Max(ExtentB.X, ExtentB.Y);

			FVector DeltaXY(OriginB.X - OriginA.X, OriginB.Y - OriginA.Y, 0.0);
			float64 DistXY = DeltaXY.Size();
			float64 MinAllowed = RadiusA + RadiusB + ExtraClearanceCm;

			if (DistXY >= MinAllowed)
			{
				continue;
			}

			FVector PushDir = DistXY > 0.01 ? (DeltaXY / DistXY) : FVector(1.0, 0.0, 0.0);
			float64 HalfPush = (MinAllowed - DistXY) * 0.5;

			ActorA.Modify();
			{ USceneComponent _Root = ActorA.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(ActorA.GetActorLocation() - (PushDir * HalfPush), false, _Sweep, true); } }
			ActorB.Modify();
			{ USceneComponent _Root = ActorB.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(ActorB.GetActorLocation() + (PushDir * HalfPush), false, _Sweep, true); } }

			TotalNudges += 1;
			bAnyOverlap = true;
		}
	}

	if (!bAnyOverlap)
	{
		break;
	}
}

FJsonObject Report;
Report.SetNumberField("propCount", Props.Num());
Report.SetNumberField("passesRun", PassesRun);
Report.SetNumberField("totalSeparationNudges", TotalNudges);
Report.SetNumberField("extraClearanceCm", ExtraClearanceCm);

UE_LOGFMT(LogAngelscript, Log, "Resolved overlapping prop footprints in {} passes with {} pairwise nudges.", PassesRun, TotalNudges);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
