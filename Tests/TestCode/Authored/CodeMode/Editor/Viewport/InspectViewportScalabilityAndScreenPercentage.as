/**
 * @version v1
 * @summary Reads active rendering scalability and screen percentage console variables to verify viewport preview parity against target quality tiers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-viewport-scalability-and-screen-percentage
 */
/**
 * @begin inspect-viewport-scalability-and-screen-percentage
 * @summary Queries r.ScreenPercentage and scalability group CVars via FConsoleVariable to flag non-100 percent preview scaling or mismatched quality tiers.
 * @topic CodeMode
 */
FConsoleVariable ScreenPctVar("r.ScreenPercentage");
FConsoleVariable ViewDistVar("sg.ViewDistanceQuality");
FConsoleVariable ShadowVar("sg.ShadowQuality");
FConsoleVariable GiVar("sg.GlobalIlluminationQuality");
FConsoleVariable ReflectionVar("sg.ReflectionQuality");
FConsoleVariable PostProcessVar("sg.PostProcessQuality");

float32 ScreenPercentage = ScreenPctVar.GetFloat();
int32 ViewDistanceQuality = ViewDistVar.GetInt();
int32 ShadowQuality = ShadowVar.GetInt();
int32 GiQuality = GiVar.GetInt();
int32 ReflectionQuality = ReflectionVar.GetInt();
int32 PostProcessQuality = PostProcessVar.GetInt();

bool bNonNativeResolution = ScreenPercentage > 0.0f && Math::Abs(ScreenPercentage - 100.0f) > 0.5f;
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
	Warning(f"Viewport rendering parity warning: ScreenPercentage={ScreenPercentage}, mixedTiers={bMixedTiers}.");
}
else
{
	Log(f"Viewport scalability is uniform at tier {ShadowQuality} with {ScreenPercentage}% screen percentage.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
