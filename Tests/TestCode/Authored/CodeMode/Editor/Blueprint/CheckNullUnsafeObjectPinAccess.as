/**
 * @version v1
 * @summary Flags nullable gameplay getters wired directly into member calls without an intervening IsValid check.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * check-null-unsafe-object-pin-access
 */
/**
 * @begin check-null-unsafe-object-pin-access
 * @summary Scans Blueprint graphs for GetPlayerController, GetPlayerPawn, GetOwner, and GetInstigator outputs wired directly to Target pins without IsValid guards.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

TArray<FString> NullableGetters;
NullableGetters.Add("GetPlayerController");
NullableGetters.Add("GetPlayerPawn");
NullableGetters.Add("GetOwner");
NullableGetters.Add("GetInstigator");
NullableGetters.Add("GetController");

FJsonArray UnsafeAccesses;
int32 AuditedBlueprints = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintNodeInfo> Nodes = BlueprintAudit::GetAllNodes(PackagePath);

	for (int32 NodeIdx = 0; NodeIdx < Nodes.Num(); ++NodeIdx)
	{
		FBlueprintNodeInfo Node = Nodes[NodeIdx];
		if (Node.NodeClass != "K2Node_CallFunction" || !NullableGetters.Contains(Node.TargetMemberName))
		{
			continue;
		}

		bool bDirectTargetDereference = BlueprintAudit::HasUnvalidatedTargetConsumer(PackagePath, Node.NodeGuid);
		if (!bDirectTargetDereference)
		{
			continue;
		}

		FJsonObject Finding;
		Finding.SetStringField("package", PackagePath);
		Finding.SetStringField("graph", Node.GraphName);
		Finding.SetStringField("nullableGetter", Node.TargetMemberName);
		Finding.SetStringField("nodeGuid", Node.NodeGuid);
		UnsafeAccesses.AddObject(Finding);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("unsafeNullAccessCount", UnsafeAccesses.Num());
Report.SetArrayField("unsafeAccesses", UnsafeAccesses);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Blueprints and flagged {} unvalidated nullable-getter dereferences.", AuditedBlueprints, UnsafeAccesses.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
