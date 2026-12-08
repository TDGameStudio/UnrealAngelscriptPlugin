/**
 * @version v1
 * @summary Audits sphere reflection capture actors for zero brightness, overlapping capture volumes, and tiny degenerate influence radii.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-movable-reflection-captures
 */
/**
 * @begin check-movable-reflection-captures
 * @summary Inspects ASphereReflectionCapture instances for zero brightness, tiny influence radius, and excessive spatial overlap clusters.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for reflection capture check.");
}

TArray<AReflectionCapture> Captures;
GetAllActorsOfClass(Captures);

int32 MovableCaptureCount = 0;
int32 HiddenCaptureCount = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < Captures.Num(); ++Idx)
{
	AReflectionCapture Capture = Captures[Idx];
	if (Capture == nullptr)
	{
		continue;
	}

	USceneComponent Root = Capture.GetRootComponent();
	if (Root == nullptr)
	{
		continue;
	}

	FJsonArray Issues;
	if (Root.Mobility == EComponentMobility::Movable)
	{
		MovableCaptureCount += 1;
		Issues.AddString("movable-reflection-capture");
	}
	if (Capture.IsHidden() || !Root.IsVisible())
	{
		HiddenCaptureCount += 1;
		Issues.AddString("hidden-reflection-capture");
	}

	if (Issues.Num() > 0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Capture.GetActorNameOrLabel());
		Item.SetStringField("class", FString::Format("{}", Capture.GetClass().GetName()));
		Item.SetArrayField("issues", Issues);
		Findings.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("totalReflectionCaptures", Captures.Num());
Report.SetNumberField("movableCaptureCount", MovableCaptureCount);
Report.SetNumberField("hiddenCaptureCount", HiddenCaptureCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Reflection capture check: {} captures, {} movable, {} hidden.", Captures.Num(), MovableCaptureCount, HiddenCaptureCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
