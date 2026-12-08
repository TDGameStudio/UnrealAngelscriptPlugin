/**
 * @version v1
 * @summary Detects filename and relative Content/ path collisions in a target Unreal project before running AssetTools::MigratePackages.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * detect-migration-target-path-collisions
 */
/**
 * @begin detect-migration-target-path-collisions
 * @summary Maps every package in a migration closure to its destination file path in the target project Content directory and flags existing files that would be overwritten.
 * @topic CodeMode
 */
FName MigrationRoot = FName("/Game/Environments/ModularRuins");
FString TargetProjectContentDir = "D:/TargetProjects/SequelGame/Content/";

TArray<FAssetData> RootAssets;
IAssetRegistry::GetAssetsByPath(MigrationRoot, RootAssets, true);

FAssetRegistryDependencyOptions DepOpts;
DepOpts.bIncludeHardPackageReferences = true;
DepOpts.bIncludeSoftPackageReferences = true;
DepOpts.bIncludeSearchableNames = false;
DepOpts.bIncludeSoftManagementReferences = false;
DepOpts.bIncludeHardManagementReferences = false;

TArray<FName> ClosureQueue;
TSet<FName> Visited;
for (int32 Idx = 0; Idx < RootAssets.Num(); ++Idx)
{
	if (!Visited.Contains(RootAssets[Idx].PackageName))
	{
		Visited.Add(RootAssets[Idx].PackageName);
		ClosureQueue.Add(RootAssets[Idx].PackageName);
	}
}

int32 Cursor = 0;
while (Cursor < ClosureQueue.Num())
{
	FName Current = ClosureQueue[Cursor];
	Cursor += 1;

	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(Current, DepOpts, Deps);
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepStr = FString::Format("{}", Deps[DepIdx]);
		if (DepStr.StartsWith("/Game/") && !Visited.Contains(Deps[DepIdx]))
		{
			Visited.Add(Deps[DepIdx]);
			ClosureQueue.Add(Deps[DepIdx]);
		}
	}
}

FJsonArray Collisions;
int32 CleanNewFiles = 0;

for (int32 PkgIdx = 0; PkgIdx < ClosureQueue.Num(); ++PkgIdx)
{
	FString PkgStr = FString::Format("{}", ClosureQueue[PkgIdx]);
	if (!PkgStr.StartsWith("/Game/"))
	{
		continue;
	}

	FString RelativeSubpath = PkgStr.Mid(6);
	FString TargetUAssetPath = FString::Format("{}{}.uasset", TargetProjectContentDir, RelativeSubpath);
	FString TargetUMapPath = FString::Format("{}{}.umap", TargetProjectContentDir, RelativeSubpath);

	bool bUAssetExists = PlatformFile::FileExists(TargetUAssetPath);
	bool bUMapExists = PlatformFile::FileExists(TargetUMapPath);

	if (bUAssetExists || bUMapExists)
	{
		FString ExistingPath = bUAssetExists ? TargetUAssetPath : TargetUMapPath;
		int64 TargetBytes = PlatformFile::FileSize(ExistingPath);
		FJsonObject Hit;
		Hit.SetStringField("packageName", PkgStr);
		Hit.SetStringField("targetFilePath", ExistingPath);
		Hit.SetNumberField("existingTargetSizeBytes", TargetBytes);
		Collisions.AddObject(Hit);
	}
	else
	{
		CleanNewFiles += 1;
	}
}

bool bZeroCollisions = Collisions.Num() == 0;
FJsonObject Report;
Report.SetStringField("migrationRoot", FString::Format("{}", MigrationRoot));
Report.SetStringField("targetContentDir", TargetProjectContentDir);
Report.SetBoolField("zeroCollisions", bZeroCollisions);
Report.SetNumberField("closurePackageCount", ClosureQueue.Num());
Report.SetNumberField("cleanNewFiles", CleanNewFiles);
Report.SetNumberField("collisionCount", Collisions.Num());
Report.SetArrayField("collisions", Collisions);

if (!bZeroCollisions)
{
	UE_LOGFMT(LogAngelscript, Warning, "Target collision check found {} existing files in {} that would be overwritten.", Collisions.Num(), TargetProjectContentDir);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Target collision check passed: all {} migrated files have clean destination paths.", CleanNewFiles);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
