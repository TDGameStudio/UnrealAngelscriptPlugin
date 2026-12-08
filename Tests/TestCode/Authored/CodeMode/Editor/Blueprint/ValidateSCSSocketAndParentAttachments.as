/**
 * @version v1
 * @summary Validates SCS node AttachToName sockets against parent mesh component templates to catch missing or renamed sockets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * validate-scs-socket-and-parent-attachments
 */
/**
 * @begin validate-scs-socket-and-parent-attachments
 * @summary Verifies that every SCS node specifying an AttachToName socket matches an existing socket on its parent USceneComponent template.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/"), BlueprintAssets, true);

FJsonArray BrokenSockets;
int32 CheckedAttachments = 0;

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
		if (Node == nullptr || Node.AttachToName.IsNone())
		{
			continue;
		}

		USceneComponent ParentTemplate = BlueprintAudit::ResolveSCSParentTemplate(BP, Node);
		if (ParentTemplate == nullptr)
		{
			continue;
		}

		CheckedAttachments += 1;
		if (!ParentTemplate.DoesSocketExist(Node.AttachToName))
		{
			FJsonObject Issue;
			Issue.SetStringField("blueprintPath", BP.GetPathName());
			Issue.SetStringField("childComponent", Node.GetVariableName().ToString());
			Issue.SetStringField("parentComponent", ParentTemplate.GetName().ToString());
			Issue.SetStringField("missingSocketName", Node.AttachToName.ToString());
			BrokenSockets.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedSocketAttachments", CheckedAttachments);
Report.SetNumberField("brokenSocketCount", BrokenSockets.Num());
Report.SetArrayField("brokenSockets", BrokenSockets);

if (BrokenSockets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} SCS nodes referencing nonexistent parent sockets out of {} checked.", BrokenSockets.Num(), CheckedAttachments);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} SCS socket attachments resolved cleanly.", CheckedAttachments);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
