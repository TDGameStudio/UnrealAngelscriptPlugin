/**
 * @version v1
 * @summary Audits FWorldConditionQueryDefinition properties on gameplay assets for missing schemas, invalid expressions, and disallowed condition structs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldConditionsInspect
 *
 * check-world-condition-query-definitions
 */
/**
 * @begin check-world-condition-query-definitions
 * @summary Extracts FWorldConditionQueryDefinition instances across /Game/Data assets and validates each condition against its active UWorldConditionSchema.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game/Data", Assets, true);

FJsonArray QueryErrors;
int32 ScannedAssets = 0;
int32 AuditedQueries = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UObject AssetObj = Assets[Index].GetAsset();
	if (AssetObj == nullptr)
	{
		continue;
	}

	TArray<FWorldConditionQueryAuditInfo> Queries;
	if (!WorldConditionsAudit::ExtractQueryDefinitions(AssetObj, Queries))
	{
		continue;
	}

	ScannedAssets += 1;
	for (int32 QIdx = 0; QIdx < Queries.Num(); ++QIdx)
	{
		AuditedQueries += 1;
		FWorldConditionQueryAuditInfo Query = Queries[QIdx];

		if (Query.bMissingSchema || Query.bInvalidExpression || Query.DisallowedConditionCount > 0 || Query.UnboundContextRefCount > 0)
		{
			FJsonObject Entry;
			Entry.SetStringField("assetPath", AssetObj.GetPathName());
			Entry.SetStringField("propertyPath", Query.PropertyPath);
			Entry.SetStringField("schemaClass", Query.SchemaClassName);
			Entry.SetBoolField("missingSchema", Query.bMissingSchema);
			Entry.SetBoolField("invalidExpression", Query.bInvalidExpression);
			Entry.SetNumberField("disallowedConditionCount", Query.DisallowedConditionCount);
			Entry.SetNumberField("unboundContextRefCount", Query.UnboundContextRefCount);
			QueryErrors.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", ScannedAssets);
Report.SetNumberField("auditedQueries", AuditedQueries);
Report.SetNumberField("errorCount", QueryErrors.Num());
Report.SetArrayField("queryErrors", QueryErrors);

if (QueryErrors.Num() > 0)
{
	Warning(f"Detected {QueryErrors.Num()} invalid FWorldConditionQueryDefinition properties across {ScannedAssets} gameplay assets.");
}
else
{
	Log(f"All {AuditedQueries} WorldCondition query definitions across {ScannedAssets} assets validated cleanly against their schemas.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
