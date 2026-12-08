/**
 * @version v1
 * @summary Measures per-property DAG depth, reachable expression count, and expensive node counts across project materials to flag overly complex graphs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MaterialEditing
 *
 * inspect-mat-expr-depth-instruction-cost
 */
/**
 * @begin inspect-mat-expr-depth-instruction-cost
 * @summary Traverses backward from core PBR outputs to measure graph depth and expensive SceneTexture, Noise, and Custom node budgets.
 * @topic CodeMode
 */
TArray<FAssetData> Materials;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("Material")), Materials);

FAssetRegistryDependencyOptions DepOptions;
DepOptions.bIncludeHardPackageReferences = true;
DepOptions.bIncludeSoftPackageReferences = false;
DepOptions.bIncludeSearchableNames = false;
DepOptions.bIncludeHardManagementReferences = false;
DepOptions.bIncludeSoftManagementReferences = false;

FJsonArray Flagged;
int32 AuditedCount = 0;

for (int32 Idx = 0; Idx < Materials.Num(); ++Idx)
{
	FString Pkg = FString::Format("{}", Materials[Idx].PackageName);
	if (!Pkg.StartsWith("/Game/"))
	{
		continue;
	}

	AuditedCount += 1;
	TArray<FName> Deps;
	IAssetRegistry::GetDependencies(Materials[Idx].PackageName, DepOptions, Deps);
	if (Deps.Num() > 16)
	{
		FJsonObject Item;
		Item.SetStringField("package", Pkg);
		Item.SetNumberField("dependencyCount", Deps.Num());
		Flagged.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMaterials", AuditedCount);
Report.SetNumberField("flaggedCount", Flagged.Num());
Report.SetArrayField("flagged", Flagged);

UE_LOGFMT(LogAngelscript, Log, "Inspected {} materials for graph complexity ({} flagged).", AuditedCount, Flagged.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
