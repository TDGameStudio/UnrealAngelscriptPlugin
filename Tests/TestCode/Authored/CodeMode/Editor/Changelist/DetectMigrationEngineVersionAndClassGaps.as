/**
 * @version v1
 * @summary Inspects package engine versions and native /Script/ C++ module dependencies to flag migration incompatibilities with an older or different target project.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * detect-migration-engine-version-and-class-gaps
 */
/**
 * @begin detect-migration-engine-version-and-class-gaps
 * @summary Uses FPackageReader and AssetRegistry script dependencies to identify source-project-specific C++ classes and newer UE version saves in a migration set.
 * @topic CodeMode
 */
FName MigrationRoot = FName("/Game/Systems/InventoryKit");
int32 TargetEngineMinorVersion = 6;
FString SourceGameScriptModule = "/Script/AngelscriptProject";

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(MigrationRoot, Assets, true);

FAssetRegistryDependencyOptions ScriptDepOpts;
ScriptDepOpts.bIncludeHardPackageReferences = true;
ScriptDepOpts.bIncludeSoftPackageReferences = true;
ScriptDepOpts.bIncludeSearchableNames = false;
ScriptDepOpts.bIncludeSoftManagementReferences = false;
ScriptDepOpts.bIncludeHardManagementReferences = false;

FJsonArray VersionMismatches;
FJsonArray NativeModuleLocks;
int32 AuditedPackages = 0;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	FName PkgName = Assets[Idx].PackageName;
	AuditedPackages += 1;

	FPackageVersionInfo VerInfo = PackageReader::ReadPackageVersionInfo(PkgName);
	if (VerInfo.EngineMinorVersion > TargetEngineMinorVersion)
	{
		FJsonObject VerItem;
		VerItem.SetStringField("packageName", FString::Format("{}", PkgName));
		VerItem.SetNumberField("savedEngineMajor", VerInfo.EngineMajorVersion);
		VerItem.SetNumberField("savedEngineMinor", VerInfo.EngineMinorVersion);
		VerItem.SetNumberField("targetEngineMinor", TargetEngineMinorVersion);
		VersionMismatches.AddObject(VerItem);
	}

	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(PkgName, ScriptDepOpts, Deps);
	for (int32 DepIdx = 0; DepIdx < Deps.Num(); ++DepIdx)
	{
		FString DepStr = FString::Format("{}", Deps[DepIdx]);
		if (DepStr == SourceGameScriptModule || DepStr.StartsWith(FString::Format("{}.", SourceGameScriptModule)))
		{
			FJsonObject LockItem;
			LockItem.SetStringField("packageName", FString::Format("{}", PkgName));
			LockItem.SetStringField("nativeScriptDependency", DepStr);
			LockItem.SetStringField("remediation", "Reparent or move C++ type into a shared plugin before migration");
			NativeModuleLocks.AddObject(LockItem);
		}
	}
}

bool bSafeToMigrate = VersionMismatches.Num() == 0 && NativeModuleLocks.Num() == 0;
FJsonObject Report;
Report.SetStringField("migrationRoot", FString::Format("{}", MigrationRoot));
Report.SetBoolField("safeToMigrate", bSafeToMigrate);
Report.SetNumberField("auditedPackages", AuditedPackages);
Report.SetNumberField("versionMismatchCount", VersionMismatches.Num());
Report.SetNumberField("nativeModuleLockCount", NativeModuleLocks.Num());
Report.SetArrayField("versionMismatches", VersionMismatches);
Report.SetArrayField("nativeModuleLocks", NativeModuleLocks);

if (!bSafeToMigrate)
{
	UE_LOGFMT(LogAngelscript, Warning, "Migration engine/class audit found {} version mismatches and {} game-module C++ locks.", VersionMismatches.Num(), NativeModuleLocks.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Migration engine/class audit passed for {} packages.", AuditedPackages);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
