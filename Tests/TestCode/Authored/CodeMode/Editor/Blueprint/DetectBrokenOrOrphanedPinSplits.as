/**
 * @version v1
 * @summary Detects orphaned pins and broken split-struct pins left behind after C++ USTRUCT or UFUNCTION refactors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:BPGraph
 *
 * detect-broken-or-orphaned-pin-splits
 */
/**
 * @begin detect-broken-or-orphaned-pin-splits
 * @summary Scans all Blueprint K2Node pins for bOrphanedPin flags and invalid split-struct pin types across /Game Blueprints.
 * @topic CodeMode
 */
TArray<FAssetData> BlueprintAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), BlueprintAssets, true);

FJsonArray BrokenPins;
int32 AuditedBlueprints = 0;
int32 OrphanedPinCount = 0;
int32 BrokenSplitStructCount = 0;

for (int32 Index = 0; Index < BlueprintAssets.Num(); ++Index)
{
	FAssetData Asset = BlueprintAssets[Index];
	if (Asset.AssetClassPath.AssetName != FName("Blueprint"))
	{
		continue;
	}

	AuditedBlueprints += 1;
	FString PackagePath = FString::Format("{}", Asset.PackageName);
	TArray<FBlueprintPinIssue> Issues = BlueprintAudit::FindBrokenOrOrphanedPins(PackagePath);

	for (int32 IssueIdx = 0; IssueIdx < Issues.Num(); ++IssueIdx)
	{
		FBlueprintPinIssue Issue = Issues[IssueIdx];
		if (Issue.bIsOrphanedPin)
		{
			OrphanedPinCount += 1;
		}
		if (Issue.bIsBrokenSplitStruct)
		{
			BrokenSplitStructCount += 1;
		}

		FJsonObject Entry;
		Entry.SetStringField("package", PackagePath);
		Entry.SetStringField("graph", Issue.GraphName);
		Entry.SetStringField("nodeTitle", Issue.NodeTitle);
		Entry.SetStringField("pinName", Issue.PinName);
		Entry.SetStringField("pinCategory", Issue.PinCategory);
		Entry.SetBoolField("orphanedPin", Issue.bIsOrphanedPin);
		Entry.SetBoolField("brokenSplitStruct", Issue.bIsBrokenSplitStruct);
		BrokenPins.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedBlueprints", AuditedBlueprints);
Report.SetNumberField("orphanedPinCount", OrphanedPinCount);
Report.SetNumberField("brokenSplitStructCount", BrokenSplitStructCount);
Report.SetArrayField("issues", BrokenPins);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Blueprints: found {} orphaned pins and {} broken split-struct pins.", AuditedBlueprints, OrphanedPinCount, BrokenSplitStructCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
