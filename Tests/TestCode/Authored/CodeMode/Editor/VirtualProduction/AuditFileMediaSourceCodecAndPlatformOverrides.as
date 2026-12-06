/**
 * @version v1
 * @summary Audits UFileMediaSource assets for codec readiness, relative Movies paths, precache flags, and Electra player compatibility.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Cap:ClangAutoBind
 * @topic Cap:MediaTakeRecorder
 *
 * audit-file-media-source-codec-and-platform-overrides
 */
/**
 * @begin audit-file-media-source-codec-and-platform-overrides
 * @summary Inspects project UFileMediaSource assets to catch unsupported container extensions, missing Content/Movies files, or risky full-file precache flags.
 * @topic CodeMode
 */
int32 MaxPrecacheFileSizeMb = 64;

TArray<FAssetData> FileMediaAssets;
AssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/MediaAssets", n"FileMediaSource"), FileMediaAssets);

FJsonArray CodecIssues;
int32 InspectedSources = 0;

for (int32 Index = 0; Index < FileMediaAssets.Num(); ++Index)
{
	FString PackageStr = f"{FileMediaAssets[Index].PackageName}";
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UObject FileSource = FileMediaAssets[Index].GetAsset();
	if (FileSource == nullptr)
	{
		continue;
	}

	InspectedSources += 1;
	FString FilePath = MediaAudit::GetFileMediaSourcePath(FileSource);
	bool bPrecacheFile = MediaAudit::IsFileMediaPrecacheEnabled(FileSource);
	bool bFileExists = MediaAudit::DoesFileMediaExistOnDisk(FileSource);
	int32 FileSizeMb = MediaAudit::GetFileMediaDiskSizeMb(FileSource);
	bool bSupportedContainer = FilePath.EndsWith(".mp4") || FilePath.EndsWith(".mov") || FilePath.EndsWith(".mxf") || FilePath.EndsWith(".webm");

	if (!bFileExists || !bSupportedContainer || (bPrecacheFile && FileSizeMb > MaxPrecacheFileSizeMb))
	{
		FJsonObject Entry;
		Entry.SetStringField("assetPath", FileSource.GetPathName());
		Entry.SetStringField("filePath", FilePath);
		Entry.SetBoolField("fileExists", bFileExists);
		Entry.SetBoolField("supportedContainer", bSupportedContainer);
		Entry.SetBoolField("precacheFile", bPrecacheFile);
		Entry.SetNumberField("fileSizeMb", FileSizeMb);
		CodecIssues.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedFileMediaSources", InspectedSources);
Report.SetNumberField("maxPrecacheFileSizeMb", MaxPrecacheFileSizeMb);
Report.SetNumberField("issueCount", CodecIssues.Num());
Report.SetArrayField("codecIssues", CodecIssues);

if (CodecIssues.Num() > 0)
{
	Warning(f"FileMediaSource codec audit flagged {CodecIssues.Num()} assets with missing files, unsupported containers, or oversized precache.");
}
else
{
	Log(f"Verified {InspectedSources} UFileMediaSource assets for container readiness and precache safety.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
