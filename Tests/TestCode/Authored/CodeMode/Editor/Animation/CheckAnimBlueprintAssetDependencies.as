/**
 * @version v1
 * @summary Audits AnimBlueprint hard package dependencies to flag bloated references to cinematics or oversized montage libraries.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:AssetPipeline
 *
 * check-anim-blueprint-asset-dependencies
 */
/**
 * @begin check-anim-blueprint-asset-dependencies
 * @summary Queries 3-arg IAssetRegistry::GetDependencies with hard package options on UAnimBlueprint assets to detect unintended cinematic or excessive montage hard references.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game/Characters", Assets, true);

FAssetRegistryDependencyOptions HardOptions;
HardOptions.bIncludeHardPackageReferences = true;
HardOptions.bIncludeSoftPackageReferences = false;
HardOptions.bIncludeSearchableNames = false;
HardOptions.bIncludeHardManagementReferences = false;
HardOptions.bIncludeSoftManagementReferences = false;

int32 MaxHardDepsBudget = 60;
int32 ScannedCount = 0;
FJsonArray BloatedAbps;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (!Assets[Index].AssetClassPath.ToString().EndsWith(".AnimBlueprint"))
	{
		continue;
	}

	ScannedCount += 1;
	TArray<FName> HardDeps;
	IAssetRegistry::GetDependencies(Assets[Index].PackageName, HardOptions, HardDeps);

	int32 CinematicRefCount = 0;
	FJsonArray SampleCinematicDeps;
	for (int32 DIdx = 0; DIdx < HardDeps.Num(); ++DIdx)
	{
		FString DepStr = f"{HardDeps[DIdx]}";
		if (DepStr.Contains("/Cinematics/") || DepStr.Contains("/Sequences/"))
		{
			CinematicRefCount += 1;
			if (SampleCinematicDeps.Num() < 5)
			{
				SampleCinematicDeps.AddString(DepStr);
			}
		}
	}

	if (HardDeps.Num() > MaxHardDepsBudget || CinematicRefCount > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("animBlueprint", f"{Assets[Index].PackageName}");
		Entry.SetNumberField("hardDependencyCount", HardDeps.Num());
		Entry.SetNumberField("cinematicDependencyCount", CinematicRefCount);
		Entry.SetArrayField("sampleCinematicDeps", SampleCinematicDeps);
		BloatedAbps.AddObject(Entry);
		Warning(f"AnimBlueprint {Assets[Index].AssetName} has {HardDeps.Num()} hard deps ({CinematicRefCount} cinematic refs).");
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAnimBlueprints", ScannedCount);
Report.SetNumberField("maxHardDepsBudget", MaxHardDepsBudget);
Report.SetNumberField("bloatedCount", BloatedAbps.Num());
Report.SetArrayField("bloatedAbps", BloatedAbps);

Log(f"Audited hard dependencies on {ScannedCount} AnimBlueprints; flagged {BloatedAbps.Num()} bloated graphs.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
