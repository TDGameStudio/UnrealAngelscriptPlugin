/**
 * @version v1
 * @summary Verifies DLC pak chunk isolation by detecting direct dependencies from one positive DLC ChunkId into a different positive DLC ChunkId.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistryTags
 *
 * verify-dlc-chunk-isolation-dependencies
 */
/**
 * @begin verify-dlc-chunk-isolation-dependencies
 * @summary Builds a package-to-ChunkId lookup across /Game/DLC/ and flags any DLC package referencing an asset belonging to another DLC chunk.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> DlcAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/DLC", DlcAssets, true);

TMap<FName, int32> PackageChunkMap;
for (int32 Index = 0; Index < DlcAssets.Num(); ++Index)
{
	FAssetData Asset = DlcAssets[Index];
	FString ChunkTag;
	if (IAssetRegistry::GetAssetTagValue(Asset, n"ChunkId", ChunkTag) && !ChunkTag.IsEmpty())
	{
		int32 ChunkId = String::Conv_StringToInt(ChunkTag);
		if (ChunkId > 0)
		{
			PackageChunkMap.Add(Asset.PackageName, ChunkId);
		}
	}
}

FJsonArray CrossChunkViolations;
for (auto MapKey, auto MapValue : PackageChunkMap)
{
	FName SourcePkg = MapKey;
	int32 SourceChunk = MapValue;

	TArray<FName> DirectDeps;
	IAssetRegistry::GetDependencies(SourcePkg, DepOptions, DirectDeps);
	for (int32 DepIdx = 0; DepIdx < DirectDeps.Num(); ++DepIdx)
	{
		FName DepPkg = DirectDeps[DepIdx];
		int32 TargetChunk = 0;
		if (PackageChunkMap.Find(DepPkg, TargetChunk) && TargetChunk > 0 && TargetChunk != SourceChunk)
		{
			FJsonObject Violation;
			Violation.SetStringField("sourcePackage", f"{SourcePkg}");
			Violation.SetNumberField("sourceChunkId", SourceChunk);
			Violation.SetStringField("targetPackage", f"{DepPkg}");
			Violation.SetNumberField("targetChunkId", TargetChunk);
			CrossChunkViolations.AddObject(Violation);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("dlcPackagesIndexed", PackageChunkMap.Num());
Report.SetNumberField("crossChunkViolationCount", CrossChunkViolations.Num());
Report.SetArrayField("crossChunkViolations", CrossChunkViolations);

if (CrossChunkViolations.Num() > 0)
{
	Warning(f"DLC chunk isolation audit detected {CrossChunkViolations.Num()} cross-DLC chunk dependencies.");
}
else
{
	Log(f"Verified {PackageChunkMap.Num()} DLC packages maintain strict chunk boundary isolation.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
