/**
 * @version v1
 * @summary Enforces architectural folder boundaries by detecting Core or Shared Blueprints that depend on Maps or Prototypes packages.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AssetRegistry
 *
 * check-bp-cross-folder-boundary-violations
 */
/**
 * @begin check-bp-cross-folder-boundary-violations
 * @summary Queries IAssetRegistry::GetDependencies for Blueprints under /Game/Core and flags illegal upward dependencies into /Game/Maps, /Game/Prototypes, or /Game/Developers.
 * @topic CodeMode
 */
FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = true;

TArray<FAssetData> CoreAssets;
IAssetRegistry::GetAssetsByPath(n"/Game/Core", CoreAssets, true);

FJsonArray BoundaryViolations;
int32 AuditedCoreBlueprints = 0;

for (int32 Index = 0; Index < CoreAssets.Num(); ++Index)
{
	FAssetData Asset = CoreAssets[Index];
	if (!Asset.AssetClassPath.ToString().EndsWith(".Blueprint"))
	{
		continue;
	}

	AuditedCoreBlueprints += 1;
	TArray<FName> Dependencies;
	IAssetRegistry::GetDependencies(Asset.PackageName, DepOptions, Dependencies);

	FJsonArray ForbiddenDeps;
	for (int32 DepIdx = 0; DepIdx < Dependencies.Num(); ++DepIdx)
	{
		FString DepPath = f"{Dependencies[DepIdx]}";
		if (DepPath.StartsWith("/Game/Maps/")
			|| DepPath.StartsWith("/Game/Prototypes/")
			|| DepPath.StartsWith("/Game/Developers/")
			|| DepPath.StartsWith("/Game/Test/"))
		{
			ForbiddenDeps.AddString(DepPath);
		}
	}

	if (ForbiddenDeps.Num() > 0)
	{
		FJsonObject Violation;
		Violation.SetStringField("coreBlueprint", f"{Asset.PackageName}");
		Violation.SetNumberField("forbiddenDependencyCount", ForbiddenDeps.Num());
		Violation.SetArrayField("forbiddenDependencies", ForbiddenDeps);
		BoundaryViolations.AddObject(Violation);
		Warning(f"Core Blueprint {Asset.PackageName} has {ForbiddenDeps.Num()} forbidden upward dependencies.");
	}
}

FJsonObject Report;
Report.SetNumberField("auditedCoreBlueprints", AuditedCoreBlueprints);
Report.SetNumberField("boundaryViolationCount", BoundaryViolations.Num());
Report.SetArrayField("violations", BoundaryViolations);

Log(f"Audited {AuditedCoreBlueprints} Core Blueprints and found {BoundaryViolations.Num()} cross-folder boundary violations.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
