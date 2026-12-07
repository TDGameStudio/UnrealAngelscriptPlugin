/**
 * @version v1
 * @summary Inspects serialized SoftObjectPath tables via FPackageReader without loading assets to detect bloated soft-reference lists and stale transient paths.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PackageReader
 *
 * profile-package-soft-object-path-table-bloat
 */
/**
 * @begin profile-package-soft-object-path-table-bloat
 * @summary Reads FPackageReader::GetSoftObjectPathList across /Game/ packages to flag packages exceeding 256 soft paths or containing /Temp/ and /Engine/Transient entries.
 * @topic CodeMode
 */
const int32 MaxRecommendedSoftPaths = 256;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game", Assets, true);

TSet<FName> SeenPackages;
FJsonArray BloatedPackages;
FJsonArray StaleTransientRefs;
int32 TotalSoftPaths = 0;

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

	TArray<FSoftObjectPath> SoftPaths;
	if (!Reader.ReadSoftObjectPathList(SoftPaths))
	{
		continue;
	}

	TotalSoftPaths += SoftPaths.Num();
	int32 TransientHits = 0;
	for (int32 sp = 0; sp < SoftPaths.Num(); ++sp)
	{
		FString PathStr = SoftPaths[sp].ToString();
		if (PathStr.StartsWith("/Temp/") || PathStr.StartsWith("/Engine/Transient") || PathStr.Contains("TRASHCLASS_"))
		{
			TransientHits += 1;
			if (StaleTransientRefs.Num() < 150)
			{
				FJsonObject BadRef;
				BadRef.SetStringField("packageName", f"{PackageName}");
				BadRef.SetStringField("staleSoftPath", PathStr);
				StaleTransientRefs.AddObject(BadRef);
			}
		}
	}

	if (SoftPaths.Num() > MaxRecommendedSoftPaths || TransientHits > 0)
	{
		FJsonObject PkgObj;
		PkgObj.SetStringField("packageName", f"{PackageName}");
		PkgObj.SetNumberField("softPathCount", SoftPaths.Num());
		PkgObj.SetNumberField("staleTransientCount", TransientHits);
		BloatedPackages.AddObject(PkgObj);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", SeenPackages.Num());
Report.SetNumberField("totalSoftPaths", TotalSoftPaths);
Report.SetNumberField("maxRecommendedSoftPaths", MaxRecommendedSoftPaths);
Report.SetNumberField("flaggedPackageCount", BloatedPackages.Num());
Report.SetNumberField("staleTransientRefCount", StaleTransientRefs.Num());
Report.SetArrayField("flaggedPackages", BloatedPackages);
Report.SetArrayField("staleTransientRefs", StaleTransientRefs);

if (BloatedPackages.Num() > 0)
{
	Warning(f"SoftObjectPath table audit flagged {BloatedPackages.Num()} packages with excessive soft paths or {StaleTransientRefs.Num()} stale transient references.");
}
else
{
	Log(f"Scanned {TotalSoftPaths} soft paths across {SeenPackages.Num()} packages with no bloat or transient leaks.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
