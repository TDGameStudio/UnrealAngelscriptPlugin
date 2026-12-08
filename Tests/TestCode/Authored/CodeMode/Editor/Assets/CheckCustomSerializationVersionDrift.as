/**
 * @version v1
 * @summary Inspects FCustomVersionContainer entries in package summaries via FPackageReader to detect stale custom serialization versions across /Game/ content.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PackageReader
 *
 * check-custom-serialization-version-drift
 */
/**
 * @begin check-custom-serialization-version-drift
 * @summary Compares per-package FCustomVersion GUID versions against the live registered FCurrentCustomVersions registry to flag outdated or unknown custom serializers.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FCustomVersionContainer CurrentVersions = FCurrentCustomVersions::GetAll();
TMap<FString, int32> LatestByGuid;
TMap<FString, FString> FriendlyByGuid;

TArray<FCustomVersion> RegisteredList = CurrentVersions.GetAllVersions();
for (int32 i = 0; i < RegisteredList.Num(); ++i)
{
	FString GuidStr = RegisteredList[i].GetGuid().ToString();
	LatestByGuid.Add(GuidStr, RegisteredList[i].Version);
	FriendlyByGuid.Add(GuidStr, FString::Format("{}", RegisteredList[i].GetFriendlyName()));
}

TSet<FName> SeenPackages;
FJsonArray DriftedPackages;
int32 UnknownGuidCount = 0;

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
	TArray<FCustomVersion> PkgVersions = Summary.GetCustomVersionContainer().GetAllVersions();
	FJsonArray StaleEntries;

	for (int32 v = 0; v < PkgVersions.Num(); ++v)
	{
		FString GuidStr = PkgVersions[v].GetGuid().ToString();
		int32 LatestVer = -1;
		if (!LatestByGuid.Find(GuidStr, LatestVer))
		{
			UnknownGuidCount += 1;
			FJsonObject UnknownObj;
			UnknownObj.SetStringField("guid", GuidStr);
			UnknownObj.SetNumberField("packageVersion", PkgVersions[v].Version);
			UnknownObj.SetStringField("status", "UnregisteredCustomVersion");
			StaleEntries.AddObject(UnknownObj);
			continue;
		}

		if (PkgVersions[v].Version < LatestVer - 2)
		{
			FString FriendlyName;
			FriendlyByGuid.Find(GuidStr, FriendlyName);
			FJsonObject DriftObj;
			DriftObj.SetStringField("guid", GuidStr);
			DriftObj.SetStringField("friendlyName", FriendlyName);
			DriftObj.SetNumberField("packageVersion", PkgVersions[v].Version);
			DriftObj.SetNumberField("currentVersion", LatestVer);
			StaleEntries.AddObject(DriftObj);
		}
	}

	if (StaleEntries.Num() > 0)
	{
		FJsonObject PkgObj;
		PkgObj.SetStringField("packageName", FString::Format("{}", PackageName));
		PkgObj.SetNumberField("staleCustomVersionCount", StaleEntries.Num());
		PkgObj.SetArrayField("staleVersions", StaleEntries);
		DriftedPackages.AddObject(PkgObj);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPackages", SeenPackages.Num());
Report.SetNumberField("registeredCustomVersions", RegisteredList.Num());
Report.SetNumberField("driftedPackageCount", DriftedPackages.Num());
Report.SetNumberField("unknownGuidHits", UnknownGuidCount);
Report.SetArrayField("driftedPackages", DriftedPackages);

if (DriftedPackages.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Custom version audit found {} packages with stale or unregistered custom serialization versions.", DriftedPackages.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} packages align with current registered custom serialization versions.", SeenPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
