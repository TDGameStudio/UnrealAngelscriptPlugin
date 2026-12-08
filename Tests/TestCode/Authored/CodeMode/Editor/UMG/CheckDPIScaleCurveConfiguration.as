/**
 * @version v1
 * @summary Evaluates UUserInterfaceSettings DPI scale curve across standard, 4K, and ultrawide resolutions for monotonic readability.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 *
 * check-dpi-scale-curve-configuration
 */
/**
 * @begin check-dpi-scale-curve-configuration
 * @summary Evaluates UUserInterfaceSettings DPI scale curve across standard, 4K, and ultrawide resolutions for monotonic readability.
 * @topic CodeMode
 */
UUserInterfaceSettings UISettings = GetDefault<UUserInterfaceSettings>();
if (UISettings == nullptr)
{
	Throw("UUserInterfaceSettings CDO is unavailable.");
}

TArray<FIntPoint> TestResolutions;
TestResolutions.Add(FIntPoint(1280, 720));
TestResolutions.Add(FIntPoint(1920, 1080));
TestResolutions.Add(FIntPoint(2560, 1440));
TestResolutions.Add(FIntPoint(3440, 1440));
TestResolutions.Add(FIntPoint(3840, 2160));

FJsonArray Samples;
FJsonArray Anomalies;
float32 PreviousScale = 0.0f;

for (int32 i = 0; i < TestResolutions.Num(); ++i)
{
	const FIntPoint& Res = TestResolutions[i];
	float32 Scale = UISettings.GetDPIScaleBasedOnSize(Res);

	FJsonObject Sample;
	Sample.SetNumberField("width", Res.X);
	Sample.SetNumberField("height", Res.Y);
	Sample.SetNumberField("dpiScale", Scale);
	Samples.AddObject(Sample);

	if (Scale < 0.5f || Scale > 3.0f)
	{
		FJsonObject Anomaly;
		Anomaly.SetStringField("resolution", FString::Format("{}x{}", Res.X, Res.Y));
		Anomaly.SetNumberField("dpiScale", Scale);
		Anomaly.SetStringField("reason", "OutOfReadabilityBounds");
		Anomalies.AddObject(Anomaly);
	}
	if (i > 0 && Res.Y > TestResolutions[i - 1].Y && Scale < PreviousScale)
	{
		FJsonObject Anomaly;
		Anomaly.SetStringField("resolution", FString::Format("{}x{}", Res.X, Res.Y));
		Anomaly.SetNumberField("dpiScale", Scale);
		Anomaly.SetStringField("reason", "NonMonotonicDPIScale");
		Anomalies.AddObject(Anomaly);
	}

	PreviousScale = Scale;
}

FJsonObject Report;
Report.SetNumberField("scaleRuleEnum", int32(UISettings.UIScaleRule));
Report.SetArrayField("samples", Samples);
Report.SetNumberField("anomalyCount", Anomalies.Num());
Report.SetArrayField("anomalies", Anomalies);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "Evaluated DPI scale curve across {} resolutions; detected {} scaling anomalies.", TestResolutions.Num(), Anomalies.Num());
/** @end */
