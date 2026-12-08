/**
 * @version v1
 * @summary Audits SCS UPrimitiveComponent templates for physics simulation enabled on non-movable Static or Stationary components.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-scs-physics-and-mobility-mismatch
 */
/**
 * @begin check-scs-physics-and-mobility-mismatch
 * @summary Inspects SCS primitive templates across Actor Blueprints to catch IsSimulatingPhysics conflicts with Static or Stationary mobility.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/"), BlueprintAssets, true);

FJsonArray MobilityConflicts;
int32 CheckedPrimitives = 0;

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
		if (Node == nullptr)
		{
			continue;
		}

		UPrimitiveComponent Prim = Cast<UPrimitiveComponent>(Node.ComponentTemplate);
		if (Prim == nullptr)
		{
			continue;
		}

		CheckedPrimitives += 1;
		bool bSimulatingPhysics = Prim.IsSimulatingPhysics();
		EComponentMobility Mobility = Prim.Mobility;

		if (bSimulatingPhysics && Mobility != EComponentMobility::Movable)
		{
			FJsonObject Issue;
			Issue.SetStringField("blueprintPath", BP.GetPathName());
			Issue.SetStringField("componentName", Node.GetVariableName().ToString());
			Issue.SetNumberField("mobilityEnum", int32(Mobility));
			MobilityConflicts.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedPrimitiveTemplates", CheckedPrimitives);
Report.SetNumberField("mobilityConflictCount", MobilityConflicts.Num());
Report.SetArrayField("mobilityConflicts", MobilityConflicts);

UE_LOGFMT(LogAngelscript, Log, "Checked {} SCS primitive templates; found {} physics-vs-mobility conflicts.", CheckedPrimitives, MobilityConflicts.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
