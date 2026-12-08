/**
 * @version v1
 * @summary Ranks the heaviest individual UObject exports across /Game/ packages by FObjectExport::SerialSize via FPackageReader to expose oversized BodySetup or DataTable blobs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PackageReader
 *
 * profile-package-export-serial-size-outliers
 */
/**
 * @begin profile-package-export-serial-size-outliers
 * @summary Walks FObjectExport::SerialSize across /Game/ package headers without loading objects and reports exports exceeding 8 MB grouped by export class name.
 * @topic CodeMode
 */
const int64 ExportSizeWarnBytes = 8 * 1024 * 1024;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TSet<FName> SeenPackages;
TMap<FString, int64> BytesByExportClass;
FJsonArray ExportOutliers;
int32 TotalExports = 0;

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

	TArray<FObjectExport> Exports;
	TArray<FObjectImport> Imports;
	Reader.GetExportMap(Exports);
	Reader.GetImportMap(Imports);
	TotalExports += Exports.Num();

	for (int32 e = 0; e < Exports.Num(); ++e)
	{
		FObjectExport Exp = Exports[e];
		FString ClassName = "Unknown";
		if (Exp.ClassIndex.IsImport())
		{
			int32 ImpIdx = Exp.ClassIndex.ToImport();
			if (ImpIdx >= 0 && ImpIdx < Imports.Num())
			{
				ClassName = FString::Format("{}", Imports[ImpIdx].ObjectName);
			}
		}

		int64 PrevBytes = 0;
		if (BytesByExportClass.Find(ClassName, PrevBytes))
		{
			BytesByExportClass[ClassName] = PrevBytes + Exp.SerialSize;
		}
		else
		{
			BytesByExportClass.Add(ClassName, Exp.SerialSize);
		}

		if (Exp.SerialSize > ExportSizeWarnBytes)
		{
			FJsonObject Outlier;
			Outlier.SetStringField("packageName", FString::Format("{}", PackageName));
			Outlier.SetStringField("exportName", FString::Format("{}", Exp.ObjectName));
			Outlier.SetStringField("exportClass", ClassName);
			Outlier.SetNumberField("serialSizeMB", float64(Exp.SerialSize) / (1024.0 * 1024.0));
			Outlier.SetBoolField("isAsset", Exp.bIsAsset);
			ExportOutliers.AddObject(Outlier);
		}
	}
}

FJsonObject ClassTotalsMB;
for (auto& __Pair : BytesByExportClass)
{
	auto ClsName = __Pair.Key;
	auto TotalBytes = __Pair.Value;
	if (TotalBytes >= 1024 * 1024)
	{
		ClassTotalsMB.SetNumberField(ClsName, float64(TotalBytes) / (1024.0 * 1024.0));
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", SeenPackages.Num());
Report.SetNumberField("totalExports", TotalExports);
Report.SetNumberField("outlierThresholdMB", float64(ExportSizeWarnBytes) / (1024.0 * 1024.0));
Report.SetNumberField("outlierCount", ExportOutliers.Num());
Report.SetObjectField("serialBytesByClassMB", ClassTotalsMB);
Report.SetArrayField("exportOutliers", ExportOutliers);

if (ExportOutliers.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Export serial-size audit found {} individual UObject exports exceeding 8 MB.", ExportOutliers.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} exports across {} packages are under the 8 MB serial-size threshold.", TotalExports, SeenPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
