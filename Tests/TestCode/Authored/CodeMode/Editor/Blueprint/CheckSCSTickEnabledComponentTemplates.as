/**
 * @version v1
 * @summary Audits SCS cosmetic component templates for PrimaryComponentTick left enabled on static meshes, decals, and billboards.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorHybrid
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-scs-tick-enabled-component-templates
 */
/**
 * @begin check-scs-tick-enabled-component-templates
 * @summary Inspects SCS ComponentTemplates across Actor Blueprints to flag cosmetic mesh, decal, and billboard components with ticking enabled.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/"), BlueprintAssets, true);

FJsonArray TickingCosmetics;
int32 AuditedNodes = 0;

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

		UActorComponent Template = Node.ComponentTemplate;
		bool bIsCosmetic = Cast<UStaticMeshComponent>(Template) != nullptr
			|| Cast<UDecalComponent>(Template) != nullptr
			|| Cast<UBillboardComponent>(Template) != nullptr;
		if (!bIsCosmetic)
		{
			continue;
		}

		AuditedNodes += 1;
		if (Template.PrimaryComponentTick.bCanEverTick && Template.PrimaryComponentTick.bStartWithTickEnabled)
		{
			FJsonObject Item;
			Item.SetStringField("blueprintPath", BP.GetPathName());
			Item.SetStringField("variableName", Node.GetVariableName().ToString());
			Item.SetStringField("componentClass", Template.GetClass().GetName().ToString());
			TickingCosmetics.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedCosmeticTemplates", AuditedNodes);
Report.SetNumberField("tickEnabledCount", TickingCosmetics.Num());
Report.SetArrayField("tickingCosmetics", TickingCosmetics);

UE_LOGFMT(LogAngelscript, Log, "Audited {} cosmetic SCS component templates; found {} with ticking enabled.", AuditedNodes, TickingCosmetics.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
