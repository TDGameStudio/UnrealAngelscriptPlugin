/**
 * @version v1
 * @summary Audits URendererSettings Working Color Space against project UOpenColorIOConfiguration source spaces to prevent double transforms.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:OpenColorIO
 *
 * check-ocio-working-color-space-project-cfg
 */
/**
 * @begin check-ocio-working-color-space-project-cfg
 * @summary Compares the engine Working Color Space choice against all project OCIO configurations to ensure each config declares a matching working space.
 * @topic CodeMode
 */
FString WorkingColorSpace = OcioAudit::GetProjectWorkingColorSpaceName();
FString ExpectedOcioKeyword = "sRGB";
if (WorkingColorSpace.Contains("ACEScg") || WorkingColorSpace.Contains("AP1"))
{
	ExpectedOcioKeyword = "ACEScg";
}
else if (WorkingColorSpace.Contains("Rec2020"))
{
	ExpectedOcioKeyword = "2020";
}

TArray<FAssetData> OcioAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/OpenColorIO"), FName("OpenColorIOConfiguration")), OcioAssets);

FJsonArray MismatchedConfigs;
int32 InspectedConfigs = 0;

for (int32 Index = 0; Index < OcioAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", OcioAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UObject OcioConfig = OcioAssets[Index].GetAsset();
	if (OcioConfig == nullptr)
	{
		continue;
	}

	InspectedConfigs += 1;
	bool bContainsMatchingSpace = OcioAudit::HasDesiredColorSpaceMatching(OcioConfig, ExpectedOcioKeyword);
	if (!bContainsMatchingSpace)
	{
		FJsonObject Entry;
		Entry.SetStringField("configAssetPath", OcioConfig.GetPathName());
		Entry.SetStringField("projectWorkingColorSpace", WorkingColorSpace);
		Entry.SetStringField("expectedOcioSpaceKeyword", ExpectedOcioKeyword);
		MismatchedConfigs.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("projectWorkingColorSpace", WorkingColorSpace);
Report.SetStringField("expectedOcioSpaceKeyword", ExpectedOcioKeyword);
Report.SetNumberField("inspectedOcioConfigs", InspectedConfigs);
Report.SetNumberField("mismatchedConfigCount", MismatchedConfigs.Num());
Report.SetArrayField("mismatchedConfigs", MismatchedConfigs);

if (MismatchedConfigs.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Working Color Space ({}) is missing a matching color space in {} OCIO configs.", WorkingColorSpace, MismatchedConfigs.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} OCIO configs align with project Working Color Space ({}).", InspectedConfigs, WorkingColorSpace);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
