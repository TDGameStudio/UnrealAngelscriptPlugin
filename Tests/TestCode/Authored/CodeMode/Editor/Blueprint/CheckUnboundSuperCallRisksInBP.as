/**
 * @version v1
 * @summary Detects Blueprint subclasses of AngelScript actors that override ReceiveBeginPlay or ReceiveEndPlay without calling the parent event.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-unbound-super-call-risks-in-bp
 */
/**
 * @begin check-unbound-super-call-risks-in-bp
 * @summary Scans Blueprint graphs inheriting from AngelScript classes via BlueprintAudit::GetAllNodes to flag missing parent Super calls.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray MissingSuperCalls;
int32 AuditedASDerivedBPs = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	FAssetData Asset = Assets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	UBlueprint BP = Cast<UBlueprint>(Asset.GetAsset());
	if (BP == nullptr || BP.GeneratedClass == nullptr)
	{
		continue;
	}

	UClass SuperCls = BP.GeneratedClass.GetSuperClass();
	if (SuperCls == nullptr || SuperCls.GetScriptModuleName().IsEmpty())
	{
		continue;
	}

	AuditedASDerivedBPs += 1;
	TArray<FBlueprintGraphNodeInfo> Nodes;
	BlueprintAudit::GetAllNodes(BP, Nodes);

	bool bHasBeginPlayEvent = false;
	bool bCallsParentBeginPlay = false;
	bool bHasEndPlayEvent = false;
	bool bCallsParentEndPlay = false;

	for (int32 NIdx = 0; NIdx < Nodes.Num(); ++NIdx)
	{
		FBlueprintGraphNodeInfo Node = Nodes[NIdx];
		if (Node.NodeClass == "K2Node_Event" && Node.MemberName == "ReceiveBeginPlay")
		{
			bHasBeginPlayEvent = true;
		}
		else if (Node.NodeClass == "K2Node_CallParentFunction" && Node.MemberName == "ReceiveBeginPlay")
		{
			bCallsParentBeginPlay = true;
		}
		else if (Node.NodeClass == "K2Node_Event" && Node.MemberName == "ReceiveEndPlay")
		{
			bHasEndPlayEvent = true;
		}
		else if (Node.NodeClass == "K2Node_CallParentFunction" && Node.MemberName == "ReceiveEndPlay")
		{
			bCallsParentEndPlay = true;
		}
	}

	if ((bHasBeginPlayEvent && !bCallsParentBeginPlay) || (bHasEndPlayEvent && !bCallsParentEndPlay))
	{
		FJsonObject Finding;
		Finding.SetStringField("blueprintPath", Asset.PackageName.ToString());
		Finding.SetStringField("asParentClass", SuperCls.GetName());
		Finding.SetBoolField("missingBeginPlaySuper", bHasBeginPlayEvent && !bCallsParentBeginPlay);
		Finding.SetBoolField("missingEndPlaySuper", bHasEndPlayEvent && !bCallsParentEndPlay);
		MissingSuperCalls.AddObject(Finding);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedASDerivedBlueprints", AuditedASDerivedBPs);
Report.SetNumberField("missingSuperCallCount", MissingSuperCalls.Num());
Report.SetArrayField("missingSuperCalls", MissingSuperCalls);

if (MissingSuperCalls.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} AngelScript-derived Blueprints overriding lifecycle events without calling Super.", MissingSuperCalls.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} AngelScript-derived Blueprints properly invoke parent lifecycle events.", AuditedASDerivedBPs);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
