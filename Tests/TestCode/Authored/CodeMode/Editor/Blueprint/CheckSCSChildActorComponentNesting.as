/**
 * @summary Audits Blueprint SCS UChildActorComponent templates for null ChildActorClass references or self-recursive nesting.
 * @topic CodeMode, EditorTest, Editor, Blueprint, CodeModeEditor, Status:PendingBind, Fixture:EditorAssetSandbox, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:BPGraph
 */

/**
 * @begin check-scs-child-actor-component-nesting
 * @summary Scans SCS UChildActorComponent templates across project Blueprints to flag empty ChildActorClass slots and recursive nesting hazards.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/"), BlueprintAssets, true);

FJsonArray Hazards;
int32 TotalChildActorComps = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	UBlueprint BP = Cast<UBlueprint>(BlueprintAssets[Index].GetAsset());
	if (BP == nullptr)
	{
		continue;
	}

	UClass OwnerGenClass = BP.GetGeneratedClass();
	TArray<USCS_Node> Nodes;
	BlueprintAudit::GetSCSNodes(BP, Nodes);

	for (int32 NodeIndex = 0; NodeIndex < Nodes.Num(); ++NodeIndex)
	{
		USCS_Node Node = Nodes[NodeIndex];
		if (Node == nullptr)
		{
			continue;
		}

		UChildActorComponent ChildComp = Cast<UChildActorComponent>(Node.ComponentTemplate);
		if (ChildComp == nullptr)
		{
			continue;
		}

		TotalChildActorComps += 1;
		UClass ChildClass = ChildComp.ChildActorClass;
		bool bMissingClass = ChildClass == nullptr;
		bool bSelfRecursive = ChildClass != nullptr && OwnerGenClass != nullptr && ChildClass.IsChildOf(OwnerGenClass);

		if (bMissingClass || bSelfRecursive)
		{
			FJsonObject Issue;
			Issue.SetStringField("blueprintPath", BP.GetPathName());
			Issue.SetStringField("componentName", Node.GetVariableName().ToString());
			Issue.SetBoolField("missingChildActorClass", bMissingClass);
			Issue.SetBoolField("selfRecursiveNesting", bSelfRecursive);
			Hazards.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalChildActorComponents", TotalChildActorComps);
Report.SetNumberField("hazardCount", Hazards.Num());
Report.SetArrayField("hazards", Hazards);

if (Hazards.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} UChildActorComponent hazards out of {} SCS templates.", Hazards.Num(), TotalChildActorComps);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} SCS UChildActorComponent templates passed nesting validation.", TotalChildActorComps);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
