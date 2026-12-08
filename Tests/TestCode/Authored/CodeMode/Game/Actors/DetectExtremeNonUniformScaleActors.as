/**
 * @version v1
 * @summary Detects actors with extreme non-uniform scale ratios that distort lightmap texel density and collision shapes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-extreme-non-uniform-scale-actors
 */
/**
 * @begin detect-extreme-non-uniform-scale-actors
 * @summary Computes max-to-min axis scale ratios on level actors and buckets moderate versus severe non-uniform stretching into JSON.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for non-uniform scale inspection.");
}

const float64 ModerateRatioThreshold = 5.0;
const float64 SevereRatioThreshold = 15.0;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ModerateCount = 0;
int32 SevereCount = 0;
float64 WorstRatio = 1.0;
FString WorstActorName = "";
FJsonArray FlaggedActors;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetRootComponent() == nullptr)
	{
		continue;
	}

	FVector Scale = Actor.GetActorScale3D();
	float64 AbsX = FMath::Abs(Scale.X);
	float64 AbsY = FMath::Abs(Scale.Y);
	float64 AbsZ = FMath::Abs(Scale.Z);

	float64 MinAxis = FMath::Min(AbsX, FMath::Min(AbsY, AbsZ));
	float64 MaxAxis = FMath::Max(AbsX, FMath::Max(AbsY, AbsZ));
	if (MinAxis <= 0.0001)
	{
		continue;
	}

	float64 AspectRatio = MaxAxis / MinAxis;
	if (AspectRatio < ModerateRatioThreshold)
	{
		continue;
	}

	if (AspectRatio > WorstRatio)
	{
		WorstRatio = AspectRatio;
		WorstActorName = Actor.GetActorNameOrLabel();
	}

	FString Severity = "moderate";
	if (AspectRatio >= SevereRatioThreshold)
	{
		SevereCount += 1;
		Severity = "severe";
	}
	else
	{
		ModerateCount += 1;
	}

	FJsonObject Record;
	Record.SetStringField("actor", Actor.GetActorNameOrLabel());
	Record.SetStringField("severity", Severity);
	Record.SetNumberField("aspectRatio", AspectRatio);
	Record.SetNumberField("minAxis", MinAxis);
	Record.SetNumberField("maxAxis", MaxAxis);
	FlaggedActors.AddObject(Record);
}

FJsonObject Result;
Result.SetNumberField("actorsInspected", AllActors.Num());
Result.SetNumberField("moderateCount", ModerateCount);
Result.SetNumberField("severeCount", SevereCount);
Result.SetNumberField("worstAspectRatio", WorstRatio);
Result.SetStringField("worstActor", WorstActorName);
Result.SetArrayField("flaggedActors", FlaggedActors);

UE_LOGFMT(LogAngelscript, Log, "Non-uniform scale audit: {} moderate, {} severe (worst={}).", ModerateCount, SevereCount, WorstRatio);
CodeMode::SetResultJson(Result.SaveToString(false));
/** @end */
