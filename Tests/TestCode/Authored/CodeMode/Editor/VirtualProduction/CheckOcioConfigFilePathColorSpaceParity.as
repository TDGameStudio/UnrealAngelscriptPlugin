/**
 * @version v1
 * @summary Audits UOpenColorIOConfiguration assets for valid relative .ocio config paths, disk file presence, and populated DesiredColorSpaces.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:OpenColorIO
 *
 * check-ocio-config-file-path-color-space-parity
 */
/**
 * @begin check-ocio-config-file-path-color-space-parity
 * @summary Inspects all project UOpenColorIOConfiguration assets to catch missing .ocio files, hardcoded absolute drive paths, or empty color space tables.
 * @topic CodeMode
 */
TArray<FAssetData> OcioAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/OpenColorIO"), FName("OpenColorIOConfiguration")), OcioAssets);

FJsonArray ConfigViolations;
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
	FString ConfigFilePath = OcioAudit::GetConfigurationFilePath(OcioConfig);
	bool bFileExists = OcioAudit::DoesConfigurationFileExist(OcioConfig);
	int32 ColorSpaceCount = OcioAudit::GetDesiredColorSpaceCount(OcioConfig);
	bool bIsAbsoluteDrive = ConfigFilePath.Contains(":/") || ConfigFilePath.Contains(":\\") || ConfigFilePath.StartsWith("\\\\");

	if (ConfigFilePath.IsEmpty() || !bFileExists || bIsAbsoluteDrive || ColorSpaceCount == 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("configAssetPath", OcioConfig.GetPathName());
		Entry.SetStringField("ocioFilePath", ConfigFilePath);
		Entry.SetBoolField("fileExistsOnDisk", bFileExists);
		Entry.SetBoolField("isAbsoluteDrivePath", bIsAbsoluteDrive);
		Entry.SetNumberField("desiredColorSpaceCount", ColorSpaceCount);
		ConfigViolations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedOcioConfigs", InspectedConfigs);
Report.SetNumberField("violationCount", ConfigViolations.Num());
Report.SetArrayField("configViolations", ConfigViolations);

if (ConfigViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "OCIO config audit flagged {} UOpenColorIOConfiguration assets with missing files or empty color spaces.", ConfigViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} UOpenColorIOConfiguration assets with valid relative .ocio paths and color spaces.", InspectedConfigs);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
