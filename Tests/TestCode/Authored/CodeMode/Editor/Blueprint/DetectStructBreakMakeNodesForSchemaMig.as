/**
 * @version v1
 * @summary Audits consumer Blueprints of a target UserDefinedStruct for BreakStruct, MakeStruct, SetFieldsInStruct, and split sub-pin nodes before schema edits.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 * @topic Cap:ClangAutoBind
 *
 * detect-struct-break-make-nodes-for-schema-mig
 */
/**
 * @begin detect-struct-break-make-nodes-for-schema-mig
 * @summary Counts MakeStruct, BreakStruct, SetFieldsInStruct, and split struct pins referencing a target UserDefinedStruct to forecast schema breakages.
 * @topic CodeMode
 */
FName TargetStructPkg = FName("/Game/Data/Structs/S_ItemDefinition");
FString TargetFieldName = "LegacyRarityTier";

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = false;

TArray<FName> ConsumerPkgs;
IAssetRegistry::GetReferencers(TargetStructPkg, RefOptions, ConsumerPkgs);

int32 BreakStructCount = 0;
int32 MakeStructCount = 0;
int32 SetFieldsCount = 0;
int32 SplitPinNodes = 0;
int32 WiredTargetFieldHits = 0;
FJsonArray AffectedBlueprints;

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
		int32 HitsInBP = 0;

		for (int32 GIdx = 0; GIdx < Graphs.Num(); ++GIdx)
		{
			UEdGraph Graph = Graphs[GIdx];
			for (int32 NIdx = 0; NIdx < Graph.Nodes.Num(); ++NIdx)
			{
				UEdGraphNode Node = Graph.Nodes[NIdx];
				bool bIsStructOp = false;

				if (Cast<UK2Node_BreakStruct>(Node) != nullptr)
				{
					BreakStructCount += 1;
					bIsStructOp = true;
				}
				else if (Cast<UK2Node_MakeStruct>(Node) != nullptr)
				{
					MakeStructCount += 1;
					bIsStructOp = true;
				}
				else if (Cast<UK2Node_SetFieldsInStruct>(Node) != nullptr)
				{
					SetFieldsCount += 1;
					bIsStructOp = true;
				}

				bool bHasSplitPin = false;
				for (int32 PIdx = 0; PIdx < Node.Pins.Num(); ++PIdx)
				{
					UEdGraphPin Pin = Node.Pins[PIdx];
					if (Pin.SubPins.Num() > 0 && Pin.PinType.PinSubCategoryObject != nullptr && Pin.PinType.PinSubCategoryObject.GetOutermost().GetFName() == TargetStructPkg)
					{
						bHasSplitPin = true;
					}
					if (Pin.PinName.ToString().Contains(TargetFieldName) && Pin.LinkedTo.Num() > 0)
					{
						WiredTargetFieldHits += 1;
						HitsInBP += 1;
					}
				}

				if (bHasSplitPin)
				{
					SplitPinNodes += 1;
				}
				if (bIsStructOp || bHasSplitPin)
				{
					HitsInBP += 1;
				}
			}
		}

		if (HitsInBP > 0)
		{
			FJsonObject Item;
			Item.SetStringField("blueprint", ConsumerPkgs[CIdx].ToString());
			Item.SetNumberField("structNodeOrPinHits", HitsInBP);
			AffectedBlueprints.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("targetStruct", TargetStructPkg.ToString());
Report.SetStringField("watchedField", TargetFieldName);
Report.SetNumberField("breakStructNodes", BreakStructCount);
Report.SetNumberField("makeStructNodes", MakeStructCount);
Report.SetNumberField("setFieldsInStructNodes", SetFieldsCount);
Report.SetNumberField("splitPinNodes", SplitPinNodes);
Report.SetNumberField("wiredTargetFieldHits", WiredTargetFieldHits);
Report.SetArrayField("affectedBlueprints", AffectedBlueprints);

UE_LOGFMT(LogAngelscript, Log, "Struct impact scan for {}: {} Break, {} Make, {} SetFields, {} split-pin nodes ({} wired hits on {}).", TargetStructPkg, BreakStructCount, MakeStructCount, SetFieldsCount, SplitPinNodes, WiredTargetFieldHits, TargetFieldName);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
