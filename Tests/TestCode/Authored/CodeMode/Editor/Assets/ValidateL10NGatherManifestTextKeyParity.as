/**
 * @version v1
 * @summary Compares package GatherableTextData entries against the localization gather manifest to detect missing keys, orphaned entries, and source-text collisions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LocalizationGather
 *
 * validate-l10-n-gather-manifest-text-key-parity
 */
/**
 * @begin validate-l10-n-gather-manifest-text-key-parity
 * @summary Reads FGatherableTextData via FPackageReader across /Game/UI and /Game/Data and cross-checks namespace+key pairs against Content/Localization/Game/Game.manifest.
 * @topic CodeMode
 */
FString ManifestPath = FPaths::ProjectContentDir() + "Localization/Game/Game.manifest";
TMap<FString, FString> ManifestSourceByKey;
bool bLoadedManifest = LocalizationAudit::LoadManifestEntries(ManifestPath, ManifestSourceByKey);

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game/UI", Assets, true);
TArray<FAssetData> DataAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Data", DataAssets, true);
Assets.Append(DataAssets);

TSet<FName> SeenPackages;
TSet<FString> PackageKeysFound;
FJsonArray MissingFromManifest;
FJsonArray SourceTextMismatches;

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

	TArray<FGatherableTextEntry> TextEntries;
	if (!Reader.ReadGatherableTextData(TextEntries))
	{
		continue;
	}

	for (int32 t = 0; t < TextEntries.Num(); ++t)
	{
		FString CompositeKey = f"{TextEntries[t].NamespaceName}::{TextEntries[t].KeyName}";
		PackageKeysFound.Add(CompositeKey);

		FString ManifestSource;
		if (!ManifestSourceByKey.Find(CompositeKey, ManifestSource))
		{
			if (MissingFromManifest.Num() < 150)
			{
				FJsonObject Miss;
				Miss.SetStringField("packageName", f"{PackageName}");
				Miss.SetStringField("textKey", CompositeKey);
				Miss.SetStringField("sourceString", TextEntries[t].SourceString);
				MissingFromManifest.AddObject(Miss);
			}
		}
		else if (!ManifestSource.Equals(TextEntries[t].SourceString, ESearchCase::CaseSensitive))
		{
			if (SourceTextMismatches.Num() < 150)
			{
				FJsonObject Mismatch;
				Mismatch.SetStringField("packageName", f"{PackageName}");
				Mismatch.SetStringField("textKey", CompositeKey);
				Mismatch.SetStringField("packageSource", TextEntries[t].SourceString);
				Mismatch.SetStringField("manifestSource", ManifestSource);
				SourceTextMismatches.AddObject(Mismatch);
			}
		}
	}
}

int32 OrphanedManifestKeyCount = 0;
for (auto KeyStr, auto SourceStr : ManifestSourceByKey)
{
	if (!PackageKeysFound.Contains(KeyStr))
	{
		OrphanedManifestKeyCount += 1;
	}
}

FJsonObject Report;
Report.SetBoolField("manifestLoaded", bLoadedManifest);
Report.SetStringField("manifestPath", ManifestPath);
Report.SetNumberField("scannedPackages", SeenPackages.Num());
Report.SetNumberField("manifestKeyCount", ManifestSourceByKey.Num());
Report.SetNumberField("packageKeyCount", PackageKeysFound.Num());
Report.SetNumberField("missingFromManifestCount", MissingFromManifest.Num());
Report.SetNumberField("sourceTextMismatchCount", SourceTextMismatches.Num());
Report.SetNumberField("orphanedManifestKeyCount", OrphanedManifestKeyCount);
Report.SetArrayField("missingFromManifest", MissingFromManifest);
Report.SetArrayField("sourceTextMismatches", SourceTextMismatches);

if (!bLoadedManifest || MissingFromManifest.Num() > 0 || SourceTextMismatches.Num() > 0)
{
	Warning(f"Localization parity audit found {MissingFromManifest.Num()} ungathered keys and {SourceTextMismatches.Num()} source-string mismatches.");
}
else
{
	Log(f"Localization manifest is in parity with {PackageKeysFound.Num()} gatherable text keys across {SeenPackages.Num()} packages.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
