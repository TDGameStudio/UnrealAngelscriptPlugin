/**
 * @version v1
 * @summary Audits sphere and box reflection capture actor counts and detects redundant captures placed too close together.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-reflection-capture-density
 */
/**
 * @begin check-reflection-capture-density
 * @summary Counts all reflection captures against a level cubemap budget and flags capture pairs within minimum spacing distance.
 * @topic CodeMode
 */
const int32 MaxLevelReflectionCaptures = 64;
const float MinCaptureSpacingCm = 150.0;

TArray<AReflectionCapture> Captures;
GetAllActorsOfClass(Captures);

int32 SphereCount = 0;
int32 BoxCount = 0;
TArray<FVector> Positions;
TArray<FString> Labels;

for (int32 Index = 0; Index < Captures.Num(); ++Index)
{
	AReflectionCapture Capture = Captures[Index];
	if (Capture == nullptr || Capture.IsHidden())
	{
		continue;
	}

	if (Cast<ASphereReflectionCapture>(Capture) != nullptr)
	{
		SphereCount += 1;
	}
	else if (Cast<ABoxReflectionCapture>(Capture) != nullptr)
	{
		BoxCount += 1;
	}

	Positions.Add(Capture.GetActorLocation());
	Labels.Add(Capture.GetActorNameOrLabel());
}

FJsonArray CrowdedPairs;
for (int32 Left = 0; Left < Positions.Num(); ++Left)
{
	for (int32 Right = Left + 1; Right < Positions.Num(); ++Right)
	{
		float Distance = Positions[Left].Distance(Positions[Right]);
		if (Distance < MinCaptureSpacingCm)
		{
			FJsonObject Pair;
			Pair.SetStringField("first", Labels[Left]);
			Pair.SetStringField("second", Labels[Right]);
			Pair.SetNumberField("distanceCm", Distance);
			CrowdedPairs.AddObject(Pair);
		}
	}
}

bool bOverBudget = Positions.Num() > MaxLevelReflectionCaptures;
if (bOverBudget || CrowdedPairs.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Reflection captures: {}/{}, crowded pairs: {}.", Positions.Num(), MaxLevelReflectionCaptures, CrowdedPairs.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Reflection captures ({} total: {} sphere, {} box) are well spaced.", Positions.Num(), SphereCount, BoxCount);
}

FJsonObject Report;
Report.SetNumberField("activeCaptureCount", Positions.Num());
Report.SetNumberField("sphereCaptureCount", SphereCount);
Report.SetNumberField("boxCaptureCount", BoxCount);
Report.SetNumberField("budgetLimit", MaxLevelReflectionCaptures);
Report.SetBoolField("overBudget", bOverBudget);
Report.SetNumberField("crowdedPairCount", CrowdedPairs.Num());
Report.SetArrayField("crowdedPairs", CrowdedPairs);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
