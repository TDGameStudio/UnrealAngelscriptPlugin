/**
 * @version v1
 * @summary Audits embedded inline bulk-data payloads via FPackageReader to identify assets whose ForceInlinePayload blocks bloat main .uasset sequential reads.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:BulkData
 *
 * profile-embedded-inline-bulk-data-bloat
 */
/**
 * @begin profile-embedded-inline-bulk-data-bloat
 * @summary Inspects FBulkDataInfo entries and EBulkDataFlags across /Game/ packages to flag inline bulk payloads exceeding 2 MB that should be moved to external .ubulk storage.
 * @topic CodeMode
 */
const int64 InlineBudgetBytes = 2 * 1024 * 1024;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TSet<FName> SeenPackages;
FJsonArray InlineBloatList;
int64 TotalInlineBytes = 0;
int64 TotalExternalBytes = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FName PackageName = Assets[Index].PackageName;
	if (SeenPackages.Contains(PackageName))
	{
		continue;
	}
	SeenPackages.Add(PackageName);

	FPackageReader Reader;
	if (!Reader.OpenPackageFile(PackageName))
	{
		continue;
	}

	TArray<FBulkDataInfo> BulkInfos;
	if (!Reader.ReadBulkDataInfoList(BulkInfos))
	{
		continue;
	}

	int64 PkgInlineBytes = 0;
	int32 InlineChunkCount = 0;
	for (int32 b = 0; b < BulkInfos.Num(); ++b)
	{
		uint32 Flags = BulkInfos[b].BulkDataFlags;
		bool bIsInline = (Flags & BULKDATA_ForceInlinePayload) != 0 || (Flags & BULKDATA_PayloadInSeperateFile) == 0;
		if (bIsInline)
		{
			PkgInlineBytes += BulkInfos[b].SizeOnDisk;
			TotalInlineBytes += BulkInfos[b].SizeOnDisk;
			InlineChunkCount += 1;
		}
		else
		{
			TotalExternalBytes += BulkInfos[b].SizeOnDisk;
		}
	}

	if (PkgInlineBytes > InlineBudgetBytes)
	{
		FJsonObject Item;
		Item.SetStringField("packageName", FString::Format("{}", PackageName));
		Item.SetNumberField("inlineChunkCount", InlineChunkCount);
		Item.SetNumberField("inlinePayloadMB", float64(PkgInlineBytes) / (1024.0 * 1024.0));
		InlineBloatList.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", SeenPackages.Num());
Report.SetNumberField("inlineBudgetMB", float64(InlineBudgetBytes) / (1024.0 * 1024.0));
Report.SetNumberField("totalInlineMB", float64(TotalInlineBytes) / (1024.0 * 1024.0));
Report.SetNumberField("totalExternalBulkMB", float64(TotalExternalBytes) / (1024.0 * 1024.0));
Report.SetNumberField("bloatedPackageCount", InlineBloatList.Num());
Report.SetArrayField("bloatedPackages", InlineBloatList);

if (InlineBloatList.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} packages with inline bulk payloads exceeding 2 MB (total inline: {} MB).", InlineBloatList.Num(), TotalInlineBytes / (1024 * 1024));
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} packages keep inline bulk payloads within the 2 MB sequential-read budget.", SeenPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
