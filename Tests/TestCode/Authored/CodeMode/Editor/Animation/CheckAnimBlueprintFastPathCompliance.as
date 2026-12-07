/**
 * @version v1
 * @summary Audits AnimBlueprint AnimGraphs for Fast-Path compliance and reports every node falling back to Blueprint VM evaluation.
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
 * check-anim-blueprint-fast-path-compliance
 */
/**
 * @begin check-anim-blueprint-fast-path-compliance
 * @summary Runs AnimAudit::CheckAnimGraphFastPath on UAnimBlueprint assets under /Game/Characters to identify slow non-Fast-Path AnimGraph nodes.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(n"/Game/Characters", Assets, true);

int32 ScannedAnimBps = 0;
int32 TotalSlowNodes = 0;
FJsonArray NonCompliantAbps;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UAnimBlueprint AnimBp = Cast<UAnimBlueprint>(Assets[Index].GetAsset());
	if (AnimBp == nullptr)
	{
		continue;
	}

	ScannedAnimBps += 1;
	TArray<FString> SlowNodeDescriptions;
	AnimAudit::CheckAnimGraphFastPath(AnimBp, SlowNodeDescriptions);

	if (SlowNodeDescriptions.Num() > 0)
	{
		TotalSlowNodes += SlowNodeDescriptions.Num();
		FJsonArray NodeList;
		for (int32 NIdx = 0; NIdx < SlowNodeDescriptions.Num(); ++NIdx)
		{
			NodeList.AddString(SlowNodeDescriptions[NIdx]);
		}

		FJsonObject Entry;
		Entry.SetStringField("animBlueprint", AnimBp.GetPathName());
		Entry.SetNumberField("slowNodeCount", SlowNodeDescriptions.Num());
		Entry.SetArrayField("slowNodes", NodeList);
		NonCompliantAbps.AddObject(Entry);
		Warning(f"AnimBlueprint {AnimBp.GetName()} has {SlowNodeDescriptions.Num()} non-Fast-Path AnimGraph nodes.");
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAnimBlueprints", ScannedAnimBps);
Report.SetNumberField("totalSlowNodes", TotalSlowNodes);
Report.SetNumberField("nonCompliantAbpCount", NonCompliantAbps.Num());
Report.SetArrayField("nonCompliantAbps", NonCompliantAbps);

Log(f"Audited Fast-Path compliance on {ScannedAnimBps} AnimBlueprints; found {TotalSlowNodes} slow nodes across {NonCompliantAbps.Num()} assets.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
