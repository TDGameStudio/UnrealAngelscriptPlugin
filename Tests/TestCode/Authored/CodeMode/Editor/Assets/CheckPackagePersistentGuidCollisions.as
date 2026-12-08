/**
 * @version v1
 * @summary Reads FPackageFileSummary::GetPersistentGuid via FPackageReader across /Game/ packages to detect duplicate package GUIDs caused by raw filesystem copies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PackageReader
 *
 * check-package-persistent-guid-collisions
 */
/**
 * @begin check-package-persistent-guid-collisions
 * @summary Maps every /Game/ package's PersistentGuid from FPackageFileSummary without loading assets and reports all packages sharing an identical GUID.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TSet<FName> SeenPackages;
TMap<FString, FString> FirstPackageByGuid;
FJsonArray GuidCollisions;
int32 InvalidGuidCount = 0;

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

	FPackageFileSummary Summary = Reader.GetPackageFileSummary();
	FGuid PersistentGuid = Summary.GetPersistentGuid();
	if (!PersistentGuid.IsValid())
	{
		InvalidGuidCount += 1;
		continue;
	}

	FString GuidStr = PersistentGuid.ToString();
	FString ExistingPkg;
	if (FirstPackageByGuid.Find(GuidStr, ExistingPkg))
	{
		FJsonObject Collision;
		Collision.SetStringField("persistentGuid", GuidStr);
		Collision.SetStringField("firstPackage", ExistingPkg);
		Collision.SetStringField("duplicatePackage", FString::Format("{}", PackageName));
		GuidCollisions.AddObject(Collision);
	}
	else
	{
		FirstPackageByGuid.Add(GuidStr, FString::Format("{}", PackageName));
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", SeenPackages.Num());
Report.SetNumberField("uniqueValidGuids", FirstPackageByGuid.Num());
Report.SetNumberField("invalidGuidPackages", InvalidGuidCount);
Report.SetNumberField("collisionCount", GuidCollisions.Num());
Report.SetArrayField("collisions", GuidCollisions);

if (GuidCollisions.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "PersistentGuid audit detected {} package GUID collisions that can corrupt DDC and incremental cook tracking.", GuidCollisions.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} valid packages have unique PersistentGuids ({} packages had uninitialized GUIDs).", FirstPackageByGuid.Num(), InvalidGuidCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
