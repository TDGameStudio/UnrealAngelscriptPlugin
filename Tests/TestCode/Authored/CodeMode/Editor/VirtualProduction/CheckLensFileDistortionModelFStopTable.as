/**
 * @version v1
 * @summary Audits Camera Calibration ULensFile assets for missing lens metadata, sparse calibration tables, and unbounded distortion coefficients.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:VirtualProduction
 *
 * check-lens-file-distortion-model-f-stop-table
 */
/**
 * @begin check-lens-file-distortion-model-f-stop-table
 * @summary Inspects all project ULensFile assets to verify valid sensor dimensions, minimum focus/zoom distortion samples, and finite Brown-Conrady terms.
 * @topic CodeMode
 */
int32 MinDistortionSamplePoints = 6;

TArray<FAssetData> LensFileAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/CameraCalibrationCore"), FName("LensFile")), LensFileAssets);

FJsonArray CalibrationIssues;
int32 InspectedLensFiles = 0;

for (int32 Index = 0; Index < LensFileAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", LensFileAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UObject LensFile = LensFileAssets[Index].GetAsset();
	if (LensFile == nullptr)
	{
		continue;
	}

	InspectedLensFiles += 1;
	FString LensModelName = VpAudit::GetLensFileModelName(LensFile);
	float32 SensorWidthMm = VpAudit::GetLensFileSensorWidthMm(LensFile);
	float32 SensorHeightMm = VpAudit::GetLensFileSensorHeightMm(LensFile);
	int32 DistortionPoints = VpAudit::GetLensFileDistortionPointCount(LensFile);
	bool bHasFiniteCoefficients = VpAudit::AreLensFileCoefficientsFinite(LensFile);

	if (LensModelName.IsEmpty() || SensorWidthMm <= 0.0f || SensorHeightMm <= 0.0f || DistortionPoints < MinDistortionSamplePoints || !bHasFiniteCoefficients)
	{
		FJsonObject Entry;
		Entry.SetStringField("lensFilePath", LensFile.GetPathName());
		Entry.SetStringField("lensModelName", LensModelName);
		Entry.SetNumberField("sensorWidthMm", SensorWidthMm);
		Entry.SetNumberField("sensorHeightMm", SensorHeightMm);
		Entry.SetNumberField("distortionPointCount", DistortionPoints);
		Entry.SetBoolField("coefficientsFinite", bHasFiniteCoefficients);
		CalibrationIssues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedLensFiles", InspectedLensFiles);
Report.SetNumberField("minDistortionSamplePoints", MinDistortionSamplePoints);
Report.SetNumberField("issueCount", CalibrationIssues.Num());
Report.SetArrayField("calibrationIssues", CalibrationIssues);

if (CalibrationIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "LensFile calibration audit flagged {} lens assets with sparse tables, invalid sensors, or non-finite coefficients.", CalibrationIssues.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} ULensFile assets with complete calibration tables and finite distortion models.", InspectedLensFiles);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
