/**
 * @version v1
 * @summary Audits Actor Blueprints for uncompiled status, missing SCS component templates, or broken parent node references.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-scs-uncompiled-and-broken-comp-trees
 */
/**
 * @begin check-scs-uncompiled-and-broken-comp-trees
 * @summary Inspects Blueprint SCS nodes to detect null ComponentTemplate entries, unresolved parent links, or dirty compilation states.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/"), BlueprintAssets, true);

FJsonArray BrokenBlueprints;
int32 AuditedBlueprints = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	UBlueprint BP = Cast<UBlueprint>(BlueprintAssets[Index].GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	AuditedBlueprints += 1;
	TArray<USCS_Node> SCSNodes;
	BlueprintAudit::GetSCSNodes(BP, SCSNodes);

	int32 NullTemplates = 0;
	int32 BrokenParents = 0;
	bool bNeedsCompile = BP.GetGeneratedClass() == nullptr;

	for (int32 NodeIndex = 0; NodeIndex < SCSNodes.Num(); ++NodeIndex)
	{
		USCS_Node Node = SCSNodes[NodeIndex];
		if (Node == nullptr)
		{
			continue;
		}

		if (Node.ComponentTemplate == nullptr)
		{
			NullTemplates += 1;
		}

		if (!Node.ParentComponentOrVariableName.IsNone() && !BlueprintAudit::DoesSCSParentExist(BP, Node))
		{
			BrokenParents += 1;
		}
	}

	if (bNeedsCompile || NullTemplates > 0 || BrokenParents > 0)
	{
		FJsonObject Issue;
		Issue.SetStringField("blueprintPath", BP.GetPathName());
		Issue.SetBoolField("missingGeneratedClass", bNeedsCompile);
		Issue.SetNumberField("nullTemplateNodes", NullTemplates);
		Issue.SetNumberField("brokenParentLinks", BrokenParents);
		BrokenBlueprints.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("brokenBlueprintCount", BrokenBlueprints.Num());
Report.SetArrayField("brokenBlueprints", BrokenBlueprints);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Blueprints for SCS tree integrity; found {} broken or uncompiled assets.", AuditedBlueprints, BrokenBlueprints.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
