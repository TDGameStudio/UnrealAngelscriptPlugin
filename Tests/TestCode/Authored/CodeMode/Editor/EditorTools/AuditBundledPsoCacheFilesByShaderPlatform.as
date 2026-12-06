/**
 * @version v1
 * @summary Audits bundled PSO cache artifacts across target shader platforms under Build/ and Content/PipelineCaches/ to flag missing platform caches.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:EditorWorkflow
 *
 * audit-bundled-pso-cache-files-by-shader-platform
 */
/**
 * @begin audit-bundled-pso-cache-files-by-shader-platform
 * @summary Checks expected shader platform bundled PSO manifest files under Project Build and Content PipelineCaches directories.
 * @topic CodeMode
 */
FString ProjectDir = FPaths::ProjectDir();
FString ProjectName = FApp::GetProjectName();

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
	FString StableCsvPath = f"{ProjectDir}Build/{Platform}/PipelineCaches/{ProjectName}_{Format}.stablepc.csv";
	FString SpcPath = f"{ProjectDir}Content/PipelineCaches/{Platform}/{ProjectName}_{Format}.spc";

	FString CsvDummy;
	bool bHasCsv = FFileHelper::LoadFileToString(CsvDummy, StableCsvPath);
	int32 CsvLines = 0;
	if (bHasCsv)
	{
		TArray<FString> Lines;
		CsvDummy.ParseIntoArrayLines(Lines, true);
		CsvLines = Lines.Num();
	}

	bool bHasSpc = FPaths::FileExists(SpcPath);
	if (!bHasCsv && !bHasSpc)
	{
		MissingCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("platform", Platform);
	Entry.SetStringField("shaderFormat", Format);
	Entry.SetBoolField("hasStableCsv", bHasCsv);
	Entry.SetNumberField("stableCsvLines", CsvLines);
	Entry.SetBoolField("hasBundledSpc", bHasSpc);
	PlatformResults.AddObject(Entry);
}

FJsonObject Report;
Report.SetBoolField("allPlatformsCovered", MissingCount == 0);
Report.SetNumberField("checkedPlatforms", Platforms.Num());
Report.SetNumberField("missingPlatformCount", MissingCount);
Report.SetArrayField("platforms", PlatformResults);

Log(f"Audited bundled PSO cache artifacts across {Platforms.Num()} shader platforms: {MissingCount} missing.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
