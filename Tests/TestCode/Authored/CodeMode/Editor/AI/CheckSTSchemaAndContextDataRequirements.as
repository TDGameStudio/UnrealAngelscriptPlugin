/**
 * @version v1
 * @summary Audits UStateTree assets for missing UStateTreeSchema assignments, disallowed node types, and missing required context data descriptors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:StateTreeInspect
 *
 * check-st-schema-and-context-data-requirements
 */
/**
 * @begin check-st-schema-and-context-data-requirements
 * @summary Inspects UStateTree::GetSchema() and editor data nodes across all /Game UStateTree assets to verify schema presence, node class allowlists, and required context data entries.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Issues;
int32 ScannedTrees = 0;
int32 NullSchemaCount = 0;
int32 DisallowedNodeCount = 0;
int32 MissingContextCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("StateTree"))
	{
		continue;
	}

	UStateTree Tree = Cast<UStateTree>(Assets[Index].GetAsset());
	if (Tree == nullptr)
	{
		continue;
	}

	ScannedTrees += 1;
	FString SchemaClassName = "";
	TArray<FString> DisallowedNodeNames;
	TArray<FString> MissingContextNames;
	StateTreeAudit::ValidateSchemaCompliance(Tree, SchemaClassName, DisallowedNodeNames, MissingContextNames);

	if (SchemaClassName.IsEmpty())
	{
		NullSchemaCount += 1;
		FJsonObject Item;
		Item.SetStringField("stateTreePath", Tree.GetPathName());
		Item.SetStringField("issue", "NullStateTreeSchema");
		Issues.AddObject(Item);
		continue;
	}

	for (int32 DIdx = 0; DIdx < DisallowedNodeNames.Num(); ++DIdx)
	{
		DisallowedNodeCount += 1;
		FJsonObject Item;
		Item.SetStringField("stateTreePath", Tree.GetPathName());
		Item.SetStringField("schemaClass", SchemaClassName);
		Item.SetStringField("nodeClass", DisallowedNodeNames[DIdx]);
		Item.SetStringField("issue", "NodeDisallowedBySchema");
		Issues.AddObject(Item);
	}

	for (int32 CIdx = 0; CIdx < MissingContextNames.Num(); ++CIdx)
	{
		MissingContextCount += 1;
		FJsonObject Item;
		Item.SetStringField("stateTreePath", Tree.GetPathName());
		Item.SetStringField("schemaClass", SchemaClassName);
		Item.SetStringField("contextName", MissingContextNames[CIdx]);
		Item.SetStringField("issue", "MissingRequiredContextData");
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedStateTrees", ScannedTrees);
Report.SetNumberField("nullSchemaCount", NullSchemaCount);
Report.SetNumberField("disallowedNodeCount", DisallowedNodeCount);
Report.SetNumberField("missingContextCount", MissingContextCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} StateTree schema issues ({} null schemas, {} disallowed nodes, {} missing contexts).", Issues.Num(), NullSchemaCount, DisallowedNodeCount, MissingContextCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UStateTree assets have valid schemas, allowed node types, and complete context data descriptors.", ScannedTrees);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
