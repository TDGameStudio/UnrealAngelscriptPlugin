/**
 * @version v1
 * @summary Inspects package FName tables via FPackageReader to flag oversized name maps and case-insensitive collisions that risk IOStore hash mismatches.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PackageReader
 *
 * profile-pkg-name-table-oversize-casing-clash
 */
/**
 * @begin profile-pkg-name-table-oversize-casing-clash
 * @summary Reads FPackageReader::GetNameMap across /Game/ packages to detect packages with over 4096 FName entries or multiple entries differing only by ASCII letter casing.
 * @topic CodeMode
 */
const int32 MaxRecommendedNameCount = 4096;

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game", Assets, true);

TSet<FName> SeenPackages;
FJsonArray OversizedPackages;
FJsonArray CasingCollisionPackages;
int32 MaxNameTableSize = 0;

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

	TArray<FString> NameMap;
	Reader.GetNameMap(NameMap);

	if (NameMap.Num() > MaxNameTableSize)
	{
		MaxNameTableSize = NameMap.Num();
	}

	if (NameMap.Num() > MaxRecommendedNameCount)
	{
		FJsonObject BigPkg;
		BigPkg.SetStringField("packageName", f"{PackageName}");
		BigPkg.SetNumberField("nameEntryCount", NameMap.Num());
		OversizedPackages.AddObject(BigPkg);
	}

	TMap<FString, FString> LowerToFirstCasing;
	FJsonArray Collisions;
	for (int32 n = 0; n < NameMap.Num(); ++n)
	{
		FString Raw = NameMap[n];
		FString Lower = Raw.ToLower();
		FString Existing;
		if (LowerToFirstCasing.Find(Lower, Existing))
		{
			if (!Existing.Equals(Raw, ESearchCase::CaseSensitive) && Collisions.Num() < 10)
			{
				Collisions.AddString(f"{Existing} vs {Raw}");
			}
		}
		else
		{
			LowerToFirstCasing.Add(Lower, Raw);
		}
	}

	if (Collisions.Num() > 0)
	{
		FJsonObject CollPkg;
		CollPkg.SetStringField("packageName", f"{PackageName}");
		CollPkg.SetNumberField("collisionCount", Collisions.Num());
		CollPkg.SetArrayField("sampleCollisions", Collisions);
		CasingCollisionPackages.AddObject(CollPkg);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", SeenPackages.Num());
Report.SetNumberField("maxNameTableSize", MaxNameTableSize);
Report.SetNumberField("oversizedPackageCount", OversizedPackages.Num());
Report.SetNumberField("casingCollisionPackageCount", CasingCollisionPackages.Num());
Report.SetArrayField("oversizedPackages", OversizedPackages);
Report.SetArrayField("casingCollisionPackages", CasingCollisionPackages);

if (OversizedPackages.Num() > 0 || CasingCollisionPackages.Num() > 0)
{
	Warning(f"NameMap audit found {OversizedPackages.Num()} oversized name tables and {CasingCollisionPackages.Num()} packages with casing collisions.");
}
else
{
	Log(f"All {SeenPackages.Num()} package name tables are compact (peak {MaxNameTableSize}) and free of casing collisions.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
