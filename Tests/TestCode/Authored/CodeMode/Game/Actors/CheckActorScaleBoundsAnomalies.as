/**
 * @version v1
 * @summary Combines actor scale and world bounding-box extent checks to flag zero-scale, inverted-scale, or oversized world actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-actor-scale-bounds-anomalies
 */
/**
 * @begin check-actor-scale-bounds-anomalies
 * @summary Inspects GetActorScale3D and GetActorBounds on every rooted actor to catch degenerate scales and abnormally huge bounding extents.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

float64 HugeExtentThresholdCm = 50000.0;
int32 InvertedCount = 0;
int32 ZeroScaleCount = 0;
int32 HugeExtentCount = 0;
FJsonArray FlaggedActors;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetRootComponent() == nullptr)
	{
		continue;
	}

	FVector Scale = Actor.GetActorScale3D();
	FVector Origin;
	FVector Extent;
	Actor.GetActorBounds(false, Origin, Extent);

	bool bInverted = (Scale.X < 0.0 || Scale.Y < 0.0 || Scale.Z < 0.0);
	bool bZeroScale = (FMath::Abs(Scale.X) < 0.001 || FMath::Abs(Scale.Y) < 0.001 || FMath::Abs(Scale.Z) < 0.001);
	float64 MaxAxisExtent = FMath::Max(Extent.X, FMath::Max(Extent.Y, Extent.Z));
	bool bHugeExtent = MaxAxisExtent > HugeExtentThresholdCm;

	if (!bInverted && !bZeroScale && !bHugeExtent)
	{
		continue;
	}

	if (bInverted)
	{
		InvertedCount += 1;
	}
	if (bZeroScale)
	{
		ZeroScaleCount += 1;
	}
	if (bHugeExtent)
	{
		HugeExtentCount += 1;
	}

	FJsonObject Item;
	Item.SetStringField("actor", Actor.GetActorNameOrLabel());
	Item.SetStringField("class", FString::Format("{}", Actor.GetClass().GetName()));
	Item.SetNumberField("maxAxisExtentCm", MaxAxisExtent);
	Item.SetBoolField("invertedScale", bInverted);
	Item.SetBoolField("zeroScale", bZeroScale);
	Item.SetBoolField("hugeExtent", bHugeExtent);
	FlaggedActors.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("invertedScaleCount", InvertedCount);
Report.SetNumberField("zeroScaleCount", ZeroScaleCount);
Report.SetNumberField("hugeExtentCount", HugeExtentCount);
Report.SetArrayField("flaggedActors", FlaggedActors);

UE_LOGFMT(LogAngelscript, Log, "Scale/bounds audit flagged {} actors (inverted={}, zeroScale={}, hugeExtent={}).", FlaggedActors.Num(), InvertedCount, ZeroScaleCount, HugeExtentCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
