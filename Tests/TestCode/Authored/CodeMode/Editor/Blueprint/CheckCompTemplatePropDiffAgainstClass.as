/**
 * @version v1
 * @summary Diffs SCS ComponentTemplate instances against their native component class CDOs to measure per-component override density.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:BPGraph
 *
 * check-comp-template-prop-diff-against-class
 */
/**
 * @begin check-comp-template-prop-diff-against-class
 * @summary Walks SCS nodes on Actor Blueprints and diffs each ComponentTemplate against its component class CDO to flag heavily customized templates.
 * @topic CodeMode
 */
const int32 HighOverrideThreshold = 15;

TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Gameplay"), BlueprintAssets, true);

FJsonArray HeavyTemplates;
int32 AuditedTemplates = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	UBlueprint BP = Cast<UBlueprint>(BlueprintAssets[Index].GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	TArray<USCS_Node> Nodes;
	BlueprintAudit::GetSCSNodes(BP, Nodes);

	for (int32 NodeIndex = 0; NodeIndex < Nodes.Num(); ++NodeIndex)
	{
		USCS_Node Node = Nodes[NodeIndex];
		if (Node == nullptr || Node.ComponentTemplate == nullptr)
		{
			continue;
		}

		UActorComponent CompTemplate = Node.ComponentTemplate;
		UObject CompClassCDO = CompTemplate.GetClass().GetDefaultObject();
		if (CompClassCDO == nullptr)
		{
			continue;
		}

		AuditedTemplates += 1;
		TArray<FString> DiffProps;
		Reflection::DiffAgainstArchetype(CompTemplate, CompClassCDO, DiffProps);

		if (DiffProps.Num() >= HighOverrideThreshold)
		{
			FJsonObject Item;
			Item.SetStringField("blueprintPath", BP.GetPathName());
			Item.SetStringField("variableName", Node.GetVariableName().ToString());
			Item.SetStringField("componentClass", CompTemplate.GetClass().GetName().ToString());
			Item.SetNumberField("overrideCount", DiffProps.Num());
			HeavyTemplates.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedComponentTemplates", AuditedTemplates);
Report.SetNumberField("highOverrideThreshold", HighOverrideThreshold);
Report.SetNumberField("heavyTemplateCount", HeavyTemplates.Num());
Report.SetArrayField("heavyTemplates", HeavyTemplates);

UE_LOGFMT(LogAngelscript, Log, "Diffed {} SCS component templates; {} exceed {} property overrides.", AuditedTemplates, HeavyTemplates.Num(), HighOverrideThreshold);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
