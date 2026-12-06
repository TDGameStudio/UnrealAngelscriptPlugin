/**
 * @version v1
 * @summary Audits all MaterialParameterCollection assets for unused collections and excessive scalar or vector parameter counts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MaterialEditing
 *
 * validate-material-parameter-collection-usage
 */
/**
 * @begin validate-material-parameter-collection-usage
 * @summary Scans UMaterialParameterCollection assets, checks referencer counts and parameter array budgets, and emits a compliance report.
 * @topic CodeMode
 */
int32 MaxScalarParams = 64;
int32 MaxVectorParams = 32;

TArray<FAssetData> Collections;
AssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/Engine", n"MaterialParameterCollection"), Collections);

FJsonArray CollectionReports;
int32 UnusedCount = 0;
int32 OverBudgetCount = 0;

for (int32 Index = 0; Index < Collections.Num(); ++Index)
{
	FString PackageName = f"{Collections[Index].PackageName}";
	if (!PackageName.StartsWith("/Game/"))
	{
		continue;
	}

	UMaterialParameterCollection Mpc = Cast<UMaterialParameterCollection>(Collections[Index].GetAsset());
	if (Mpc == nullptr)
	{
		continue;
	}

	FAssetRegistryDependencyOptions DepOptions;
	TArray<FName> Referencers;
	AssetRegistry::GetReferencers(Collections[Index].PackageName, DepOptions, Referencers);
	int32 ScalarCount = Mpc.ScalarParameters.Num();
	int32 VectorCount = Mpc.VectorParameters.Num();
	bool bUnused = Referencers.Num() == 0;
	bool bOverBudget = ScalarCount > MaxScalarParams || VectorCount > MaxVectorParams;

	if (bUnused)
	{
		UnusedCount += 1;
	}
	if (bOverBudget)
	{
		OverBudgetCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("assetPath", Mpc.GetPathName());
	Entry.SetNumberField("scalarParameters", ScalarCount);
	Entry.SetNumberField("vectorParameters", VectorCount);
	Entry.SetNumberField("referencerCount", Referencers.Num());
	Entry.SetBoolField("isUnused", bUnused);
	Entry.SetBoolField("exceedsBudget", bOverBudget);
	CollectionReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalCollections", CollectionReports.Num());
Report.SetNumberField("unusedCollections", UnusedCount);
Report.SetNumberField("overBudgetCollections", OverBudgetCount);
Report.SetArrayField("collections", CollectionReports);

Log(f"Audited {CollectionReports.Num()} MaterialParameterCollections: {UnusedCount} unused, {OverBudgetCount} over budget.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
