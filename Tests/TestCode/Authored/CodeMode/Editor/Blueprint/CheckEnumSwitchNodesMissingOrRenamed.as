/**
 * @version v1
 * @summary Audits UK2Node_SwitchEnum and Select nodes referencing a UserDefinedEnum for orphaned pins and unwired enumerator cases.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * check-enum-switch-nodes-missing-or-renamed
 */
/**
 * @begin check-enum-switch-nodes-missing-or-renamed
 * @summary Inspects SwitchEnum and Select nodes across consumer Blueprints of a UserDefinedEnum to detect orphaned pins and missing default branches.
 * @topic CodeMode
 */
FName TargetEnumPkg = FName("/Game/Data/Enums/E_CombatDamageType");

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = false;

TArray<FName> ConsumerPkgs;
IAssetRegistry::GetReferencers(TargetEnumPkg, RefOptions, ConsumerPkgs);

int32 SwitchNodesScanned = 0;
int32 NodesWithOrphanPins = 0;
int32 NodesMissingDefaultPin = 0;
FJsonArray Findings;

for (int32 CIdx = 0; CIdx < ConsumerPkgs.Num(); ++CIdx)
{
	TArray<FAssetData> PkgAssets;
	IAssetRegistry::GetAssetsByPackageName(ConsumerPkgs[CIdx], PkgAssets);
	for (int32 AIdx = 0; AIdx < PkgAssets.Num(); ++AIdx)
	{
		UBlueprint BP = Cast<UBlueprint>(PkgAssets[AIdx].GetAsset());
		if (BP == nullptr)
		{
			continue;
		}

		TArray<UEdGraph> Graphs;
		BP.GetAllGraphs(Graphs);
		for (int32 GIdx = 0; GIdx < Graphs.Num(); ++GIdx)
		{
			UEdGraph Graph = Graphs[GIdx];
			for (int32 NIdx = 0; NIdx < Graph.Nodes.Num(); ++NIdx)
			{
				UK2Node_SwitchEnum SwitchNode = Cast<UK2Node_SwitchEnum>(Graph.Nodes[NIdx]);
				if (SwitchNode == nullptr || SwitchNode.Enum == nullptr)
				{
					continue;
				}
				if (SwitchNode.Enum.GetOutermost().GetFName() != TargetEnumPkg)
				{
					continue;
				}

				SwitchNodesScanned += 1;
				int32 OrphanCount = 0;
				int32 UnwiredEnumPins = 0;

				for (int32 PIdx = 0; PIdx < SwitchNode.Pins.Num(); ++PIdx)
				{
					UEdGraphPin Pin = SwitchNode.Pins[PIdx];
					if (Pin.bOrphanedPin)
					{
						OrphanCount += 1;
					}
					else if (Pin.Direction == EGPD_Output && Pin.PinType.PinCategory == FName("exec") && Pin.LinkedTo.Num() == 0)
					{
						UnwiredEnumPins += 1;
					}
				}

				bool bMissingDefault = !SwitchNode.bHasDefaultPin;
				if (OrphanCount > 0)
				{
					NodesWithOrphanPins += 1;
				}
				if (bMissingDefault)
				{
					NodesMissingDefaultPin += 1;
				}

				if (OrphanCount > 0 || UnwiredEnumPins > 0 || bMissingDefault)
				{
					FJsonObject Item;
					Item.SetStringField("blueprint", ConsumerPkgs[CIdx].ToString());
					Item.SetStringField("graph", Graph.GetName());
					Item.SetNumberField("orphanPins", OrphanCount);
					Item.SetNumberField("unwiredEnumCases", UnwiredEnumPins);
					Item.SetBoolField("missingDefaultPin", bMissingDefault);
					Findings.AddObject(Item);
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("targetEnum", TargetEnumPkg.ToString());
Report.SetNumberField("switchNodesScanned", SwitchNodesScanned);
Report.SetNumberField("nodesWithOrphanPins", NodesWithOrphanPins);
Report.SetNumberField("nodesMissingDefaultPin", NodesMissingDefaultPin);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Audited {} SwitchEnum nodes for {}: {} with orphan pins, {} missing default pin.", SwitchNodesScanned, TargetEnumPkg, NodesWithOrphanPins, NodesMissingDefaultPin);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
