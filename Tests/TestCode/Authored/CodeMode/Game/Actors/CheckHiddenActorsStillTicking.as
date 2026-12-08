/**
 * @version v1
 * @summary Audits hidden level actors that still have primary actor tick enabled, wasting per-frame CPU time on invisible objects.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-hidden-actors-still-ticking
 */
/**
 * @begin check-hidden-actors-still-ticking
 * @summary Finds actors hidden in game with active primary ticks, breaks down counts by class, and highlights unthrottled zero-interval ticks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for hidden ticking actor audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 HiddenTotal = 0;
int32 HiddenTickingCount = 0;
int32 HiddenUnthrottledCount = 0;
TMap<FString, int32> ClassHistogram;
FJsonArray Offenders;

for (int32 Idx = 0; Idx < Actors.Num(); ++Idx)
{
	AActor Actor = Actors[Idx];
	if (Actor == nullptr || !Actor.IsHidden())
	{
		continue;
	}

	HiddenTotal += 1;
	if (!Actor.IsActorTickEnabled())
	{
		continue;
	}

	HiddenTickingCount += 1;
	USceneComponent Root = Actor.GetRootComponent();
	float32 TickInterval = Root != nullptr ? Root.GetComponentTickInterval() : 0.0f;
	bool bEveryFrame = TickInterval <= 0.0f;
	if (bEveryFrame)
	{
		HiddenUnthrottledCount += 1;
	}

	FString ClassName = FString::Format("{}", Actor.GetClass().GetName());
	int32 PrevCount = 0;
	ClassHistogram.Find(ClassName, PrevCount);
	ClassHistogram.Add(ClassName, PrevCount + 1);

	FJsonObject Item;
	Item.SetStringField("actor", Actor.GetActorNameOrLabel());
	Item.SetStringField("className", ClassName);
	Item.SetNumberField("tickInterval", TickInterval);
	Item.SetBoolField("ticksEveryFrame", bEveryFrame);
	Offenders.AddObject(Item);
}

FJsonObject HistogramJson;
TArray<FString> ClassHistogramKeys;
ClassHistogram.GetKeys(ClassHistogramKeys);
for (int32 KeyIdx = 0; KeyIdx < ClassHistogramKeys.Num(); ++KeyIdx)
{
	FString Key = ClassHistogramKeys[KeyIdx];
	int32 Value = ClassHistogram[Key];
	HistogramJson.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetNumberField("hiddenActorTotal", HiddenTotal);
Report.SetNumberField("hiddenTickingCount", HiddenTickingCount);
Report.SetNumberField("hiddenUnthrottledCount", HiddenUnthrottledCount);
Report.SetObjectField("classBreakdown", HistogramJson);
Report.SetArrayField("offenders", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Hidden tick audit: {} of {} hidden actors are still ticking ({} every frame).", HiddenTickingCount, HiddenTotal, HiddenUnthrottledCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
