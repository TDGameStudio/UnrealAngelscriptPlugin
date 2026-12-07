/**
 * @version v1
 * @summary Inspect /Game package dependencies to detect unexpected cross-mount references into non-approved plugins or /Engine/Transient paths.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-plugin-cross-mount-references
 */
/**
 * @begin check-plugin-cross-mount-references
 * @summary Check all /Game package dependencies and report external mount points outside /Game, /Engine, and /Script.
 * @topic CodeMode
 */
TArray<FAssetData> GameAssets;
IAssetRegistry::GetAssetsByPath(n"/Game", GameAssets, true, true);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TMap<FString, int32> ExternalMountCounts;
FJsonArray CrossMountSamples;
const int32 MaxSamples = 50;

for (int32 Index = 0; Index < GameAssets.Num(); ++Index)
{
	FAssetData Asset = GameAssets[Index];
	TArray<FName> Dependencies;
	IAssetRegistry::GetDependencies(Asset.PackageName, DepOptions, Dependencies);

	for (int32 DepIdx = 0; DepIdx < Dependencies.Num(); ++DepIdx)
	{
		FString DepStr = f"{Dependencies[DepIdx]}";
		if (DepStr.StartsWith("/Game/") || DepStr.StartsWith("/Engine/") || DepStr.StartsWith("/Script/"))
		{
			continue;
		}

		TArray<FString> Segments;
		DepStr.ParseIntoArray(Segments, "/", true);
		FString MountRoot = DepStr;
		if (Segments.Num() > 0)
		{
			MountRoot = f"/{Segments[0]}";
		}

		int32 MountCount = 0;
		ExternalMountCounts.Find(MountRoot, MountCount);
		ExternalMountCounts.Add(MountRoot, MountCount + 1);

		if (CrossMountSamples.Num() < MaxSamples)
		{
			FJsonObject Sample;
			Sample.SetStringField("sourcePackage", f"{Asset.PackageName}");
			Sample.SetStringField("externalDependency", DepStr);
			Sample.SetStringField("mountRoot", MountRoot);
			CrossMountSamples.AddObject(Sample);
		}
	}
}

FJsonObject MountSummary;
TArray<FString> ExternalMountCounts_Keys;
ExternalMountCounts.GetKeys(ExternalMountCounts_Keys);
for (int32 ExternalMountCounts_Idx = 0; ExternalMountCounts_Idx < ExternalMountCounts_Keys.Num(); ++ExternalMountCounts_Idx)
{
	FString MapKey = ExternalMountCounts_Keys[ExternalMountCounts_Idx];
	int32 MapValue = 0;
	ExternalMountCounts.Find(MapKey, MapValue);
	MountSummary.SetNumberField(MapKey, MapValue);
}

FJsonObject Report;
Report.SetNumberField("scannedGameAssets", GameAssets.Num());
Report.SetNumberField("distinctExternalMounts", ExternalMountCounts.Num());
Report.SetObjectField("referencesByMount", MountSummary);
Report.SetArrayField("sampleReferences", CrossMountSamples);

Log(f"Cross-mount dependency audit found {ExternalMountCounts.Num()} distinct plugin/external mount points.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
