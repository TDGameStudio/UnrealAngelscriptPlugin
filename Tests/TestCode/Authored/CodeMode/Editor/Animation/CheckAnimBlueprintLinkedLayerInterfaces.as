/**
 * @version v1
 * @summary Audits AnimLayerInterface implementations across AnimBlueprints for empty stub graphs and missing required layer outputs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:BPGraph
 *
 * check-anim-blueprint-linked-layer-interfaces
 */
/**
 * @begin check-anim-blueprint-linked-layer-interfaces
 * @summary Inspects UAnimBlueprint implemented UAnimLayerInterface graphs to detect disconnected output pose pins or unimplemented weapon/locomotion layers.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Characters"), Assets, true);

int32 ScannedCount = 0;
int32 AuditedLayers = 0;
FJsonArray Issues;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimBlueprint AnimBp = Cast<UAnimBlueprint>(Assets[Index].GetAsset());
	if (AnimBp == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	TArray<FName> LayerNames;
	AnimAudit::GetImplementedAnimLayerNames(AnimBp, LayerNames);

	for (int32 LIdx = 0; LIdx < LayerNames.Num(); ++LIdx)
	{
		AuditedLayers += 1;
		FName LayerName = LayerNames[LIdx];
		bool bOutputConnected = AnimAudit::IsAnimLayerOutputConnected(AnimBp, LayerName);
		int32 NodeCount = AnimAudit::GetAnimLayerNodeCount(AnimBp, LayerName);

		if (!bOutputConnected || NodeCount <= 1)
		{
			FJsonObject Entry;
			Entry.SetStringField("animBlueprint", AnimBp.GetPathName());
			Entry.SetStringField("layerName", FString::Format("{}", LayerName));
			Entry.SetBoolField("outputConnected", bOutputConnected);
			Entry.SetNumberField("nodeCount", NodeCount);
			Issues.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAnimBlueprints", ScannedCount);
Report.SetNumberField("auditedLayers", AuditedLayers);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} AnimLayerInterface graphs across {} AnimBlueprints; found {} disconnected or stub layers.", AuditedLayers, ScannedCount, Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
