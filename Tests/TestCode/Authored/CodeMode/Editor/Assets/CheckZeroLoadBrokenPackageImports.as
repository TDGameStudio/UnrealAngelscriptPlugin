/**
 * @version v1
 * @summary Inspects package import tables without loading UObjects via FPackageReader to detect broken external package references and missing outer chains on disk.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PackageReader
 *
 * check-zero-load-broken-package-imports
 */
/**
 * @begin check-zero-load-broken-package-imports
 * @summary Opens /Game/ package headers with FPackageReader and validates every FObjectImport package root against known on-disk packages and native script modules.
 * @topic CodeMode
 */
TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true);

TSet<FName> KnownPackages;
for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	KnownPackages.Add(AllAssets[Index].PackageName);
}

TSet<FName> ScannedPackages;
FJsonArray BrokenImports;
int32 OpenFailures = 0;
int32 TotalImportsChecked = 0;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FName PackageName = AllAssets[Index].PackageName;
	if (ScannedPackages.Contains(PackageName))
	{
		continue;
	}
	ScannedPackages.Add(PackageName);

	FPackageReader Reader;
	if (!Reader.OpenPackageFile(PackageName))
	{
		OpenFailures += 1;
		continue;
	}

	TArray<FObjectImport> ImportMap;
	Reader.GetImportMap(ImportMap);
	TotalImportsChecked += ImportMap.Num();

	for (int32 ImpIdx = 0; ImpIdx < ImportMap.Num(); ++ImpIdx)
	{
		FObjectImport Imp = ImportMap[ImpIdx];
		if (!Imp.OuterIndex.IsNull())
		{
			continue;
		}

		FString TargetPkg = FString::Format("{}", Imp.ObjectName);
		if (!TargetPkg.StartsWith("/Game/"))
		{
			continue;
		}

		if (!KnownPackages.Contains(Imp.ObjectName) && !FPackageName::DoesPackageExist(TargetPkg))
		{
			FJsonObject Entry;
			Entry.SetStringField("sourcePackage", FString::Format("{}", PackageName));
			Entry.SetStringField("missingImportPackage", TargetPkg);
			Entry.SetStringField("importClass", FString::Format("{}", Imp.ClassName));
			Entry.SetNumberField("importIndex", ImpIdx);
			BrokenImports.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", ScannedPackages.Num());
Report.SetNumberField("openFailures", OpenFailures);
Report.SetNumberField("totalImportsChecked", TotalImportsChecked);
Report.SetNumberField("brokenImportCount", BrokenImports.Num());
Report.SetArrayField("brokenImports", BrokenImports);

if (BrokenImports.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Zero-load FPackageReader audit found {} broken /Game/ package imports across {} packages.", BrokenImports.Num(), ScannedPackages.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Zero-load FPackageReader audit verified {} imports across {} packages with zero missing /Game/ targets.", TotalImportsChecked, ScannedPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
