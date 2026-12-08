/**
 * @version v1
 * @summary Audits non-volume actors with abnormally large world bounding boxes that degrade occlusion culling and World Partition grid placement.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-huge-bounding-box-outliers
 */
/**
 * @begin check-huge-bounding-box-outliers
 * @summary Measures actor bounds half-extents across the level, excluding volumes and landscapes, and flags actors exceeding the extent budget.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for bounding box outlier audit.");
}

const float64 MaxExtentThreshold = 10000.0;
TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 OutlierCount = 0;
float64 LargestExtent = 0.0;
FString LargestActorLabel = "";
FJsonArray Outliers;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr || Actor.GetRootComponent() == nullptr)
	{
		continue;
	}

	if (Cast<AVolume>(Actor) != nullptr || Cast<ALandscapeProxy>(Actor) != nullptr || Cast<AWorldSettings>(Actor) != nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector BoxExtent;
	Actor.GetActorBounds(false, Origin, BoxExtent);

	float64 MaxAxisExtent = FMath::Max(BoxExtent.X, FMath::Max(BoxExtent.Y, BoxExtent.Z));
	if (MaxAxisExtent > LargestExtent)
	{
		LargestExtent = MaxAxisExtent;
		LargestActorLabel = Actor.GetActorNameOrLabel();
	}

	if (MaxAxisExtent <= MaxExtentThreshold)
	{
		continue;
	}

	OutlierCount += 1;
	FJsonObject Entry;
	Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
	Entry.SetStringField("className", FString::Format("{}", Actor.GetClass().GetName()));
	Entry.SetNumberField("extentX", BoxExtent.X);
	Entry.SetNumberField("extentY", BoxExtent.Y);
	Entry.SetNumberField("extentZ", BoxExtent.Z);
	Entry.SetNumberField("maxHalfExtent", MaxAxisExtent);
	Outliers.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("extentThresholdCm", MaxExtentThreshold);
Report.SetNumberField("outlierCount", OutlierCount);
Report.SetNumberField("largestHalfExtent", LargestExtent);
Report.SetStringField("largestActor", LargestActorLabel);
Report.SetArrayField("outliers", Outliers);

UE_LOGFMT(LogAngelscript, Log, "Bounds outlier audit: {} non-volume actors exceed {} cm half-extent (largest={}).", OutlierCount, MaxExtentThreshold, LargestExtent);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
