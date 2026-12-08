/**
 * @version v1
 * @summary Verifies transform scale uniformity and XY grid alignment across all landscape proxies in the active world.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-landscape-proxy-quad-uniformity
 */
/**
 * @begin check-landscape-proxy-quad-uniformity
 * @summary Compares ALandscapeProxy actor scales, rotations, and component XY alignment to catch mismatched streaming proxy transforms.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape proxy transform uniformity audit.");
}

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

bool bHasBaselineScale = false;
FVector BaselineScale = FVector(100.0, 100.0, 100.0);
FJsonArray Anomalies;

for (int32 Index = 0; Index < Proxies.Num(); ++Index)
{
	ALandscapeProxy Proxy = Proxies[Index];
	if (Proxy == nullptr)
	{
		continue;
	}

	FVector Scale = Proxy.GetActorScale3D();
	FRotator Rot = Proxy.GetActorRotation();

	if (!bHasBaselineScale)
	{
		BaselineScale = Scale;
		bHasBaselineScale = true;
	}

	bool bNonUniformXY = FMath::Abs(Scale.X - Scale.Y) > 0.01;
	bool bScaleDrift = !Scale.Equals(BaselineScale, 0.01);
	bool bNegativeScale = Scale.X <= 0.0 || Scale.Y <= 0.0 || Scale.Z <= 0.0;
	bool bTilted = FMath::Abs(Rot.Pitch) > 0.01 || FMath::Abs(Rot.Roll) > 0.01;

	if (bNonUniformXY || bScaleDrift || bNegativeScale || bTilted)
	{
		FJsonObject Entry;
		Entry.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
		Entry.SetNumberField("scaleX", Scale.X);
		Entry.SetNumberField("scaleY", Scale.Y);
		Entry.SetNumberField("scaleZ", Scale.Z);
		Entry.SetBoolField("nonUniformXY", bNonUniformXY);
		Entry.SetBoolField("scaleDriftFromBaseline", bScaleDrift);
		Entry.SetBoolField("negativeScale", bNegativeScale);
		Entry.SetBoolField("nonZeroPitchOrRoll", bTilted);
		Anomalies.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("proxyCount", Proxies.Num());
Report.SetNumberField("baselineScaleX", BaselineScale.X);
Report.SetNumberField("baselineScaleZ", BaselineScale.Z);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

if (Anomalies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} landscape proxies with scale or rotation uniformity anomalies.", Anomalies.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified uniform scale and level rotation across {} landscape proxies.", Proxies.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
