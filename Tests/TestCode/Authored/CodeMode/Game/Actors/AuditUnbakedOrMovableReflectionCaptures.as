/**
 * @version v1
 * @summary Audits sphere reflection capture actors for zero brightness, overlapping capture volumes, and tiny degenerate influence radii.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-unbaked-or-movable-reflection-captures
 */
/**
 * @begin audit-unbaked-or-movable-reflection-captures
 * @summary Inspects ASphereReflectionCapture instances for zero brightness, tiny influence radius, and excessive spatial overlap clusters.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for reflection capture audit.");
}

const float32 MinUsefulRadius = 50.0f;
TArray<ASphereReflectionCapture> Captures;
GetAllActorsOfClass(Captures);

int32 ZeroBrightnessCount = 0;
int32 TinyRadiusCount = 0;
int32 DenseOverlapPairs = 0;
FJsonArray Anomalies;

for (int32 Idx = 0; Idx < Captures.Num(); ++Idx)
{
	ASphereReflectionCapture Capture = Captures[Idx];
	if (Capture == nullptr || Capture.CaptureComponent == nullptr)
	{
		continue;
	}

	USphereReflectionCaptureComponent Comp = Cast<USphereReflectionCaptureComponent>(Capture.CaptureComponent);
	if (Comp == nullptr)
	{
		continue;
	}

	FJsonArray Issues;
	if (Comp.Brightness <= 0.0f)
	{
		ZeroBrightnessCount += 1;
		Issues.AddString("zero-brightness");
	}
	if (Comp.InfluenceRadius < MinUsefulRadius)
	{
		TinyRadiusCount += 1;
		Issues.AddString("tiny-influence-radius");
	}

	if (Issues.Num() > 0)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Capture.GetActorNameOrLabel());
		Item.SetNumberField("brightness", Comp.Brightness);
		Item.SetNumberField("influenceRadius", Comp.InfluenceRadius);
		Item.SetArrayField("issues", Issues);
		Anomalies.AddObject(Item);
	}

	FVector LocA = Capture.GetActorLocation();
	for (int32 OtherIdx = Idx + 1; OtherIdx < Captures.Num(); ++OtherIdx)
	{
		ASphereReflectionCapture Other = Captures[OtherIdx];
		if (Other == nullptr)
		{
			continue;
		}
		USphereReflectionCaptureComponent OtherComp = Cast<USphereReflectionCaptureComponent>(Other.CaptureComponent);
		if (OtherComp == nullptr)
		{
			continue;
		}

		float64 Dist = LocA.Distance(Other.GetActorLocation());
		if (Dist < Math::Min(Comp.InfluenceRadius, OtherComp.InfluenceRadius) * 0.25)
		{
			DenseOverlapPairs += 1;
		}
	}
}

FJsonObject Report;
Report.SetNumberField("sphereReflectionCaptures", Captures.Num());
Report.SetNumberField("zeroBrightnessCount", ZeroBrightnessCount);
Report.SetNumberField("tinyRadiusCount", TinyRadiusCount);
Report.SetNumberField("denseOverlapPairs", DenseOverlapPairs);
Report.SetArrayField("anomalies", Anomalies);

Log(f"Reflection capture audit: {Captures.Num()} captures, {ZeroBrightnessCount} zero-brightness, {DenseOverlapPairs} densely overlapping pairs.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
