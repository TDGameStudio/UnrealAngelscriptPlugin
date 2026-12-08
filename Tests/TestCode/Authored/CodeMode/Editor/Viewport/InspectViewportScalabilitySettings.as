/**
 * @version v1
 * @summary Reads active rendering scalability and screen percentage console variables to verify viewport preview parity against target quality tiers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-viewport-scalability-settings
 */
/**
 * @begin inspect-viewport-scalability-settings
 * @summary Queries r.ScreenPercentage and scalability group CVars via FConsoleVariable to flag non-100 percent preview scaling or mismatched quality tiers.
 * @topic CodeMode
 */
FConsoleVariable ScreenPctVar("r.ScreenPercentage", 100.0f);
FConsoleVariable ViewDistVar("sg.ViewDistanceQuality", 3);
FConsoleVariable ShadowVar("sg.ShadowQuality", 3);
FConsoleVariable GiVar("sg.GlobalIlluminationQuality", 3);
FConsoleVariable ReflectionVar("sg.ReflectionQuality", 3);
FConsoleVariable PostProcessVar("sg.PostProcessQuality", 3);

float32 ScreenPercentage = ScreenPctVar.GetFloat();
int32 ViewDistanceQuality = ViewDistVar.GetInt();
int32 ShadowQuality = ShadowVar.GetInt();
int32 GiQuality = GiVar.GetInt();
int32 ReflectionQuality = ReflectionVar.GetInt();
int32 PostProcessQuality = PostProcessVar.GetInt();

bool bNonNativeResolution = ScreenPercentage > 0.0f && FMath::Abs(ScreenPercentage - 100.0f) > 0.5f;
bool bMixedTiers = (ViewDistanceQuality != ShadowQuality) || (ShadowQuality != GiQuality) || (GiQuality != ReflectionQuality);

FJsonObject Report;
Report.SetNumberField("screenPercentage", ScreenPercentage);
Report.SetNumberField("viewDistanceQuality", ViewDistanceQuality);
Report.SetNumberField("shadowQuality", ShadowQuality);
Report.SetNumberField("globalIlluminationQuality", GiQuality);
Report.SetNumberField("reflectionQuality", ReflectionQuality);
Report.SetNumberField("postProcessQuality", PostProcessQuality);
Report.SetBoolField("nonNativeScreenPercentage", bNonNativeResolution);
Report.SetBoolField("mixedScalabilityTiers", bMixedTiers);

if (bNonNativeResolution || bMixedTiers)
{
	UE_LOGFMT(LogAngelscript, Warning, "Viewport rendering parity warning: ScreenPercentage={}, mixedTiers={}.", ScreenPercentage, bMixedTiers);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Viewport scalability is uniform at tier {} with {}% screen percentage.", ShadowQuality, ScreenPercentage);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
