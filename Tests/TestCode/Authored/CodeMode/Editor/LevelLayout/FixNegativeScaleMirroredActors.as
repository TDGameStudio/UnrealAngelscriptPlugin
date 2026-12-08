/**
 * @version v1
 * @summary Detects and repairs level actors with negative scale axes that invert triangle winding and physics hulls.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * fix-negative-scale-mirrored-actors
 */
/**
 * @begin fix-negative-scale-mirrored-actors
 * @summary Scans all actors in the world for negative X, Y, or Z scale components, restores positive magnitudes, and flags inverted handedness.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 RepairedCount = 0;
int32 InvertedHandednessCount = 0;
FJsonArray RepairedList;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FVector Scale = Actor.GetActorScale3D();
	int32 NegativeAxes = 0;
	if (Scale.X < 0.0)
	{
		NegativeAxes += 1;
	}
	if (Scale.Y < 0.0)
	{
		NegativeAxes += 1;
	}
	if (Scale.Z < 0.0)
	{
		NegativeAxes += 1;
	}

	if (NegativeAxes == 0)
	{
		continue;
	}

	bool bInvertedHandedness = (NegativeAxes % 2 == 1);
	if (bInvertedHandedness)
	{
		InvertedHandednessCount += 1;
	}

	FVector PositiveScale(FMath::Abs(Scale.X), FMath::Abs(Scale.Y), FMath::Abs(Scale.Z));
	Actor.Modify();
	Actor.SetActorScale3D(PositiveScale);
	RepairedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("negativeAxisCount", NegativeAxes);
	Entry.SetBoolField("hadInvertedHandedness", bInvertedHandedness);
	RepairedList.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("repairedCount", RepairedCount);
Report.SetNumberField("invertedHandednessCount", InvertedHandednessCount);
Report.SetArrayField("repairedActors", RepairedList);

UE_LOGFMT(LogAngelscript, Log, "Repaired {} negatively scaled actors ({} had inverted handedness).", RepairedCount, InvertedHandednessCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
