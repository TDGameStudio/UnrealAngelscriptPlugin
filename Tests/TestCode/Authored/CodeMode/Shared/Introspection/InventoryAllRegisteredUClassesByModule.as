/**
 * @version v1
 * @summary Summarizes all registered UClass instances grouped by outer package prefix to inspect engine and project reflection footprint.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * inventory-all-registered-uclasses-by-module
 */
/**
 * @begin inventory-all-registered-uclasses-by-module
 * @summary Iterates UClass::GetAllClasses to categorize engine, script, and game package classes into a compact package histogram.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

TMap<FString, int32> PackageCounts;
int32 EnginePrefixCount = 0;
int32 ScriptPrefixCount = 0;
int32 GamePrefixCount = 0;
int32 OtherPrefixCount = 0;

for (int32 Index = 0; Index < AllClasses.Num(); ++Index)
{
	UClass Cls = AllClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	UObject OuterObj = Cls.GetOuter();
	FString PackageName = OuterObj != nullptr ? OuterObj.GetPathName() : "Unknown";

	if (PackageName.StartsWith("/Script/Engine"))
	{
		EnginePrefixCount += 1;
	}
	else if (PackageName.StartsWith("/Script/"))
	{
		ScriptPrefixCount += 1;
	}
	else if (PackageName.StartsWith("/Game/"))
	{
		GamePrefixCount += 1;
	}
	else
	{
		OtherPrefixCount += 1;
	}

	int32 Prior = 0;
	if (PackageCounts.Contains(PackageName))
	{
		Prior = PackageCounts[PackageName];
	}
	PackageCounts.Add(PackageName, Prior + 1);
}

FJsonArray TopPackages;
TArray<FString> PackageCounts_Keys;
PackageCounts.GetKeys(PackageCounts_Keys);
for (int32 PackageCounts_Idx = 0; PackageCounts_Idx < PackageCounts_Keys.Num(); ++PackageCounts_Idx)
{
	FString PkgName = PackageCounts_Keys[PackageCounts_Idx];
	int32 ClsCount = PackageCounts[PkgName];
	if (ClsCount >= 25 && TopPackages.Num() < 100)
	{
		FJsonObject Bucket;
		Bucket.SetStringField("package", PkgName);
		Bucket.SetNumberField("classCount", ClsCount);
		TopPackages.AddObject(Bucket);
	}
}

FJsonObject Report;
Report.SetNumberField("totalClasses", AllClasses.Num());
Report.SetNumberField("uniquePackages", PackageCounts.Num());
Report.SetNumberField("engineClasses", EnginePrefixCount);
Report.SetNumberField("scriptClasses", ScriptPrefixCount);
Report.SetNumberField("gameClasses", GamePrefixCount);
Report.SetNumberField("otherClasses", OtherPrefixCount);
Report.SetArrayField("highDensityPackages", TopPackages);

UE_LOGFMT(LogAngelscript, Log, "Scanned {} registered UClasses across {} packages.", AllClasses.Num(), PackageCounts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
