/**
 * @version v1
 * @summary Audits shipping /Game/ assets to detect reverse-leaks referencing /Game/Tests/, /Game/QA/, or /Game/Debug/ packages.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-game-to-test-asset-leak
 */
/**
 * @begin check-game-to-test-asset-leak
 * @summary Inspects non-test /Game/ packages via IAssetRegistry::GetDependencies and reports shipping assets that pull in QA, test, or debug content.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(n"/Game", AllAssets, true);

TArray<FString> ForbiddenPrefixes;
ForbiddenPrefixes.Add("/Game/Tests/");
ForbiddenPrefixes.Add("/Game/QA/");
ForbiddenPrefixes.Add("/Game/Debug/");

TSet<FName> VisitedPackages;
FJsonArray ReverseLeaks;
int32 ShippingPackageCount = 0;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FName PkgName = AllAssets[Index].PackageName;
	if (VisitedPackages.Contains(PkgName))
	{
		continue;
	}
	VisitedPackages.Add(PkgName);

	FString PkgPath = f"{PkgName}";
	bool bIsTestOwned = false;
	for (int32 PrefixIdx = 0; PrefixIdx < ForbiddenPrefixes.Num(); ++PrefixIdx)
	{
		if (PkgPath.StartsWith(ForbiddenPrefixes[PrefixIdx]))
		{
			bIsTestOwned = true;
			break;
		}
	}

	if (bIsTestOwned)
	{
		continue;
	}

	ShippingPackageCount += 1;

	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(PkgName, DepOptions, Deps);
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepPath = f"{Deps[DepIdx]}";
		for (int32 PrefixIdx = 0; PrefixIdx < ForbiddenPrefixes.Num(); ++PrefixIdx)
		{
			if (DepPath.StartsWith(ForbiddenPrefixes[PrefixIdx]))
			{
				FJsonObject Entry;
				Entry.SetStringField("shippingPackage", PkgPath);
				Entry.SetStringField("testDependency", DepPath);
				Entry.SetStringField("matchedPrefix", ForbiddenPrefixes[PrefixIdx]);
				ReverseLeaks.AddObject(Entry);
				break;
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("shippingPackagesAudited", ShippingPackageCount);
Report.SetNumberField("reverseLeakCount", ReverseLeaks.Num());
Report.SetArrayField("reverseLeaks", ReverseLeaks);

if (ReverseLeaks.Num() > 0)
{
	Warning(f"Detected {ReverseLeaks.Num()} shipping-to-test reverse leaks.");
}
else
{
	Log(f"Clean shipping boundary across {ShippingPackageCount} packages.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
