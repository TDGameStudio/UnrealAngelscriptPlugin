/**
 * @version v1
 * @summary Audits UImgMediaSource assets for hardcoded absolute sequence paths, missing frame files, and unset frame rate overrides.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MediaTakeRecorder
 *
 * check-img-media-source-sequence-paths-frame-rat
 */
/**
 * @begin check-img-media-source-sequence-paths-frame-rat
 * @summary Inspects all project UImgMediaSource EXR/PNG image sequences to ensure relative Content/Movies paths, valid disk frames, and explicit frame rates.
 * @topic CodeMode
 */
TArray<FAssetData> ImgSources;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/ImgMedia"), FName("ImgMediaSource")), ImgSources);

FJsonArray SourceViolations;
int32 InspectedSources = 0;

for (int32 Index = 0; Index < ImgSources.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", ImgSources[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UObject ImgSource = ImgSources[Index].GetAsset();
	if (ImgSource == nullptr)
	{
		continue;
	}

	InspectedSources += 1;
	FString SequencePath = MediaAudit::GetImgMediaSequencePath(ImgSource);
	float32 OverrideFps = MediaAudit::GetImgMediaFrameRateOverride(ImgSource);
	bool bFirstFrameExists = MediaAudit::DoesImgMediaSequenceExistOnDisk(ImgSource);
	bool bIsAbsoluteDrive = SequencePath.Contains(":/") || SequencePath.Contains(":\\") || SequencePath.StartsWith("\\\\");

	if (SequencePath.IsEmpty() || bIsAbsoluteDrive || !bFirstFrameExists || OverrideFps <= 0.0f)
	{
		FJsonObject Entry;
		Entry.SetStringField("assetPath", ImgSource.GetPathName());
		Entry.SetStringField("sequencePath", SequencePath);
		Entry.SetBoolField("isAbsoluteDrivePath", bIsAbsoluteDrive);
		Entry.SetBoolField("firstFrameExists", bFirstFrameExists);
		Entry.SetNumberField("frameRateOverride", OverrideFps);
		SourceViolations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedImgMediaSources", InspectedSources);
Report.SetNumberField("violationCount", SourceViolations.Num());
Report.SetArrayField("sourceViolations", SourceViolations);

if (SourceViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "ImgMediaSource audit flagged {} image sequences with broken paths, absolute drives, or missing FPS.", SourceViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UImgMediaSource assets have valid relative sequence paths and explicit frame rates.", InspectedSources);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
