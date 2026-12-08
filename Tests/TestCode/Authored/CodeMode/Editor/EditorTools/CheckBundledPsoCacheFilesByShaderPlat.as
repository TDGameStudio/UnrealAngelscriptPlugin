/**
 * @version v1
 * @summary Audits bundled PSO cache artifacts across target shader platforms under Build/ and Content/PipelineCaches/ to flag missing platform caches.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 *
 * check-bundled-pso-cache-files-by-shader-plat
 */
/**
 * @begin check-bundled-pso-cache-files-by-shader-plat
 * @summary Checks expected shader platform bundled PSO manifest files under Project Build and Content PipelineCaches directories.
 * @topic CodeMode
 */
FString ProjectDir = FPaths::ProjectDir();
FString ProjectName = "AngelscriptProject";

TArray<FString> Platforms;
Platforms.Add("Windows");
Platforms.Add("Linux");
Platforms.Add("Android");
Platforms.Add("IOS");

TArray<FString> ShaderFormats;
ShaderFormats.Add("PCD3D_SM6");
ShaderFormats.Add("SF_VULKAN_SM5");
ShaderFormats.Add("SF_VULKAN_ES31_ANDROID");
ShaderFormats.Add("SF_METAL");

FJsonArray PlatformResults;
int32 MissingCount = 0;

for (int32 i = 0; i < Platforms.Num(); ++i)
{
	FString Platform = Platforms[i];
	FString Format = ShaderFormats[i];
	FString StableCsvPath = FString::Format("{}Build/{}/PipelineCaches/{}_{}.stablepc.csv", ProjectDir, Platform, ProjectName, Format);
	FString SpcPath = FString::Format("{}Content/PipelineCaches/{}/{}_{}.spc", ProjectDir, Platform, ProjectName, Format);

	bool bHasCsv = FPaths::FileExists(StableCsvPath);
	bool bHasSpc = FPaths::FileExists(SpcPath);
	if (!bHasCsv && !bHasSpc)
	{
		MissingCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("platform", Platform);
	Entry.SetStringField("shaderFormat", Format);
	Entry.SetBoolField("hasStableCsv", bHasCsv);
	Entry.SetBoolField("hasBundledSpc", bHasSpc);
	PlatformResults.AddObject(Entry);
}

FJsonObject Report;
Report.SetBoolField("allPlatformsCovered", MissingCount == 0);
Report.SetNumberField("checkedPlatforms", Platforms.Num());
Report.SetNumberField("missingPlatformCount", MissingCount);
Report.SetArrayField("platforms", PlatformResults);

UE_LOGFMT(LogAngelscript, Log, "Audited bundled PSO cache artifacts across {} shader platforms: {} missing.", Platforms.Num(), MissingCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
