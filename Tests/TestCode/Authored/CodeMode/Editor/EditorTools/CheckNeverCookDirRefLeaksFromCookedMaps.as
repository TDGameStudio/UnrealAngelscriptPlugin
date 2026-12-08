/**
 * @version v1
 * @summary Walks AssetRegistry dependencies from /Game/Maps levels to detect hard references leaking into Developers, Test, or NeverCook folders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-never-cook-dir-ref-leaks-from-cooked-maps
 */
/**
 * @begin check-never-cook-dir-ref-leaks-from-cooked-maps
 * @summary Inspects hard package dependencies of production /Game/Maps worlds and flags references pointing to excluded developer or test directories.
 * @topic CodeMode
 */
TArray<FAssetData> MapAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Maps"), MapAssets, true);

TArray<FString> ForbiddenPrefixes;
ForbiddenPrefixes.Add("/Game/Developers/");
ForbiddenPrefixes.Add("/Game/Test/");
ForbiddenPrefixes.Add("/Game/Debug/");
ForbiddenPrefixes.Add("/Game/Temp/");

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;

FJsonArray Leaks;
int32 MapsScanned = 0;

for (int32 i = 0; i < MapAssets.Num(); ++i)
{
	if (!MapAssets[i].AssetClassPath.ToString().EndsWith(".World"))
	{
		continue;
	}

	MapsScanned += 1;
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(MapAssets[i].PackageName, DepOptions, Deps);

	for (int32 d = 0; d < Deps.Num(); ++d)
	{
		FString DepPkg = Deps[d].ToString();
		for (int32 p = 0; p < ForbiddenPrefixes.Num(); ++p)
		{
			if (DepPkg.StartsWith(ForbiddenPrefixes[p]))
			{
				FJsonObject Leak;
				Leak.SetStringField("mapPackage", MapAssets[i].PackageName.ToString());
				Leak.SetStringField("forbiddenDependency", DepPkg);
				Leak.SetStringField("matchedRule", ForbiddenPrefixes[p]);
				Leaks.AddObject(Leak);
			}
		}
	}
}

FJsonObject Report;
Report.SetBoolField("passed", Leaks.Num() == 0);
Report.SetNumberField("mapsScanned", MapsScanned);
Report.SetNumberField("leakCount", Leaks.Num());
Report.SetArrayField("leaks", Leaks);

if (Leaks.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} hard references from /Game/Maps into NeverCook/Developers folders.", Leaks.Num());
}
UE_LOGFMT(LogAngelscript, Log, "Scanned {} maps under /Game/Maps for NeverCook leaks: {} found.", MapsScanned, Leaks.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
