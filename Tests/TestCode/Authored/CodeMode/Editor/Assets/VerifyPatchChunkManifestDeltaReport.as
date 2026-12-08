/**
 * @version v1
 * @summary Generates a live-ops patch chunk manifest summary for packages assigned to ChunkId 100 or higher and checks for unintended base-game referencers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * verify-patch-chunk-manifest-delta-report
 */
/**
 * @begin verify-patch-chunk-manifest-delta-report
 * @summary Collects packages tagged with ChunkId >= 100, tallies patch disk size, and flags any Chunk 0 base package that directly references a patch-only package.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> AllAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), AllAssets, true);

const int32 MinPatchChunkId = 100;
TSet<FName> PatchPackages;
int64 TotalPatchBytes = 0;
FJsonArray PatchManifest;
FJsonArray BaseToPatchLeaks;

for (int32 Index = 0; Index < AllAssets.Num(); ++Index)
{
	FAssetData Asset = AllAssets[Index];
	if (PatchPackages.Contains(Asset.PackageName))
	{
		continue;
	}

	FString ChunkTag;
	if (!IAssetRegistry::GetAssetTagValue(Asset, FName("ChunkId"), ChunkTag) || ChunkTag.IsEmpty())
	{
		continue;
	}

	int32 ChunkId = String::Conv_StringToInt(ChunkTag);
	if (ChunkId < MinPatchChunkId)
	{
		continue;
	}

	PatchPackages.Add(Asset.PackageName);
	int64 DiskBytes = IAssetRegistry::GetPackageDiskSize(Asset.PackageName);
	if (DiskBytes > 0)
	{
		TotalPatchBytes += DiskBytes;
	}

	FJsonObject ManifestEntry;
	ManifestEntry.SetStringField("packageName", FString::Format("{}", Asset.PackageName));
	ManifestEntry.SetNumberField("chunkId", ChunkId);
	ManifestEntry.SetNumberField("diskSizeKB", DiskBytes / 1024);
	PatchManifest.AddObject(ManifestEntry);

	TArray<FName> Referencers;
	IAssetRegistry::GetReferencers(Asset.PackageName, DepOptions, Referencers);
	for (int32 RefIdx = 0; RefIdx < Referencers.Num(); ++RefIdx)
	{
		FString RefStr = FString::Format("{}", Referencers[RefIdx]);
		if (RefStr.StartsWith("/Game/Core/") || RefStr.StartsWith("/Game/Maps/Shipping/"))
		{
			FJsonObject Leak;
			Leak.SetStringField("baseReferencer", RefStr);
			Leak.SetStringField("patchPackage", FString::Format("{}", Asset.PackageName));
			Leak.SetNumberField("patchChunkId", ChunkId);
			BaseToPatchLeaks.AddObject(Leak);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("patchPackageCount", PatchPackages.Num());
Report.SetNumberField("totalPatchSizeMB", float64(TotalPatchBytes) / (1024.0 * 1024.0));
Report.SetNumberField("baseToPatchLeakCount", BaseToPatchLeaks.Num());
Report.SetArrayField("baseToPatchLeaks", BaseToPatchLeaks);
Report.SetArrayField("patchManifest", PatchManifest);

if (BaseToPatchLeaks.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Patch manifest audit found {} base-game references pointing into live-ops patch chunks.", BaseToPatchLeaks.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Patch manifest verified: {} packages totaling {} MB with zero base leaks.", PatchPackages.Num(), TotalPatchBytes / (1024 * 1024));
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
