/**
 * @version v1
 * @summary Audits level actors and scene components for zero or near-zero scale axes that break physics cooking and bounds culling.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-zero-or-tiny-scale-actors
 */
/**
 * @begin check-zero-or-tiny-scale-actors
 * @summary Identifies degenerate zero-scale and flattened tiny-scale actors below a safety epsilon and reports severity metrics.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("Cannot audit tiny scales without an active world.");
}

const float64 MinSafeScale = 0.001;
TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

FJsonArray DegenerateList;
int32 FullyCollapsedCount = 0;
int32 FlattenedAxisCount = 0;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Current = Actors[Idx];
	if (Current == nullptr || Current.GetRootComponent() == nullptr)
	{
		continue;
	}

	FVector Scale = Current.GetActorScale3D();
	float64 AbsX = FMath::Abs(Scale.X);
	float64 AbsY = FMath::Abs(Scale.Y);
	float64 AbsZ = FMath::Abs(Scale.Z);

	int32 TinyAxes = 0;
	if (AbsX < MinSafeScale)
	{
		TinyAxes += 1;
	}
	if (AbsY < MinSafeScale)
	{
		TinyAxes += 1;
	}
	if (AbsZ < MinSafeScale)
	{
		TinyAxes += 1;
	}

	if (TinyAxes == 0)
	{
		continue;
	}

	FString Category = "flattened";
	if (TinyAxes == 3)
	{
		FullyCollapsedCount += 1;
		Category = "fully-collapsed";
	}
	else
	{
		FlattenedAxisCount += 1;
	}

	FJsonObject Item;
	Item.SetStringField("label", Current.GetActorNameOrLabel());
	Item.SetStringField("category", Category);
	Item.SetNumberField("tinyAxisCount", TinyAxes);
	Item.SetNumberField("minAxisScale", FMath::Min(AbsX, FMath::Min(AbsY, AbsZ)));
	DegenerateList.AddObject(Item);
}

FJsonObject Summary;
Summary.SetNumberField("totalScanned", Actors.Num());
Summary.SetNumberField("epsilonThreshold", MinSafeScale);
Summary.SetNumberField("fullyCollapsedCount", FullyCollapsedCount);
Summary.SetNumberField("flattenedCount", FlattenedAxisCount);
Summary.SetArrayField("degenerateActors", DegenerateList);

UE_LOGFMT(LogAngelscript, Log, "Zero/tiny scale audit complete: {} collapsed, {} flattened.", FullyCollapsedCount, FlattenedAxisCount);
CodeMode::SetResultJson(Summary.SaveToString(false));
/** @end */
