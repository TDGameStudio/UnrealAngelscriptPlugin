/**
 * @version v1
 * @summary Parses FObjectExport tables via FPackageReader to detect unreferenced non-asset orphan exports left inside saved packages.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PackageReader
 *
 * check-unreferenced-package-exports
 */
/**
 * @begin check-unreferenced-package-exports
 * @summary Inspects export outer indices and preload dependency links via FPackageReader to identify non-public orphan exports wasting package disk space.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TSet<FName> VisitedPackages;
FJsonArray OrphanExportPackages;
int32 TotalOrphanExports = 0;
int64 TotalOrphanBytes = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FName PackageName = Assets[Index].PackageName;
	if (VisitedPackages.Contains(PackageName))
	{
		continue;
	}
	VisitedPackages.Add(PackageName);

	FPackageReader Reader;
	if (!Reader.OpenPackageFile(PackageName))
	{
		continue;
	}

	TArray<FObjectExport> ExportMap;
	Reader.GetExportMap(ExportMap);
	if (ExportMap.Num() <= 1)
	{
		continue;
	}

	TSet<int32> ReferencedIndices;
	for (int32 ExpIdx = 0; ExpIdx < ExportMap.Num(); ++ExpIdx)
	{
		FObjectExport Exp = ExportMap[ExpIdx];
		if (Exp.bIsAsset || (Exp.ObjectFlags & RF_Public) != 0)
		{
			ReferencedIndices.Add(ExpIdx);
		}
		if (Exp.OuterIndex.IsExport())
		{
			ReferencedIndices.Add(Exp.OuterIndex.ToExport());
		}
		if (Exp.TemplateIndex.IsExport())
		{
			ReferencedIndices.Add(Exp.TemplateIndex.ToExport());
		}
	}

	int32 PackageOrphanCount = 0;
	int64 PackageOrphanBytes = 0;
	FJsonArray SampleNames;
	for (int32 ExpIdx = 0; ExpIdx < ExportMap.Num(); ++ExpIdx)
	{
		FObjectExport Exp = ExportMap[ExpIdx];
		if (ReferencedIndices.Contains(ExpIdx))
		{
			continue;
		}
		if (!Exp.OuterIndex.IsNull())
		{
			continue;
		}

		PackageOrphanCount += 1;
		PackageOrphanBytes += Exp.SerialSize;
		if (SampleNames.Num() < 5)
		{
			SampleNames.AddString(FString::Format("{}", Exp.ObjectName));
		}
	}

	if (PackageOrphanCount > 0)
	{
		TotalOrphanExports += PackageOrphanCount;
		TotalOrphanBytes += PackageOrphanBytes;

		FJsonObject Record;
		Record.SetStringField("packageName", FString::Format("{}", PackageName));
		Record.SetNumberField("exportCount", ExportMap.Num());
		Record.SetNumberField("orphanExportCount", PackageOrphanCount);
		Record.SetNumberField("orphanSerialBytes", PackageOrphanBytes);
		Record.SetArrayField("sampleOrphanNames", SampleNames);
		OrphanExportPackages.AddObject(Record);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", VisitedPackages.Num());
Report.SetNumberField("affectedPackages", OrphanExportPackages.Num());
Report.SetNumberField("totalOrphanExports", TotalOrphanExports);
Report.SetNumberField("totalOrphanKB", float64(TotalOrphanBytes) / 1024.0);
Report.SetArrayField("packages", OrphanExportPackages);

if (TotalOrphanExports > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} unreferenced root orphan exports ({} KB) across {} packages.", TotalOrphanExports, TotalOrphanBytes / 1024, OrphanExportPackages.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} scanned packages have clean export ownership graphs.", VisitedPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
