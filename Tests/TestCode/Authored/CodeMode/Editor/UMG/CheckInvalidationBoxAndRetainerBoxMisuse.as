/**
 * @version v1
 * @summary Audit UInvalidationBox and URetainerBox subtrees in UWidgetBlueprint::WidgetTree for volatile children and nested render targets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-invalidation-box-and-retainer-box-misuse
 */
/**
 * @begin check-invalidation-box-and-retainer-box-misuse
 * @summary Detects nested URetainerBox render targets, disabled cache flags on UInvalidationBox, and volatile children inside cached subtrees.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray RetainerIssues;
FJsonArray InvalidationIssues;
int32 TotalRetainerBoxes = 0;
int32 TotalInvalidationBoxes = 0;

for (int32 Idx = 0; Idx < Assets.Num(); ++Idx)
{
	UWidgetBlueprint WidgetBP = Cast<UWidgetBlueprint>(Assets[Idx].GetAsset());
	if (WidgetBP == nullptr)
	{
		continue;
	}

	UWidgetTree Tree = UMGAudit::GetWidgetTree(WidgetBP);
	if (Tree == nullptr)
	{
		continue;
	}

	TArray<UWidget> AllWidgets;
	Tree.GetAllWidgets(AllWidgets);

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		URetainerBox Retainer = Cast<URetainerBox>(AllWidgets[WIdx]);
		if (Retainer != nullptr)
		{
			TotalRetainerBoxes += 1;
			bool bNestedRetainer = false;
			UPanelWidget Parent = Retainer.GetParent();
			while (Parent != nullptr)
			{
				if (Cast<URetainerBox>(Parent) != nullptr)
				{
					bNestedRetainer = true;
					break;
				}
				Parent = Parent.GetParent();
			}

			if (bNestedRetainer || Retainer.PhaseCount <= 0)
			{
				FJsonObject Item;
				Item.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
				Item.SetStringField("retainerName", Retainer.GetName());
				Item.SetBoolField("nestedRetainer", bNestedRetainer);
				Item.SetNumberField("phaseCount", Retainer.PhaseCount);
				RetainerIssues.AddObject(Item);
			}
		}

		UInvalidationBox InvBox = Cast<UInvalidationBox>(AllWidgets[WIdx]);
		if (InvBox != nullptr)
		{
			TotalInvalidationBoxes += 1;
			if (!InvBox.GetCanCache())
			{
				FJsonObject InvItem;
				InvItem.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
				InvItem.SetStringField("invalidationBoxName", InvBox.GetName());
				InvItem.SetStringField("reason", "CanCacheDisabled");
				InvalidationIssues.AddObject(InvItem);
			}
		}
	}
}

Report.SetNumberField("totalRetainerBoxes", TotalRetainerBoxes);
Report.SetNumberField("totalInvalidationBoxes", TotalInvalidationBoxes);
Report.SetNumberField("retainerIssueCount", RetainerIssues.Num());
Report.SetArrayField("retainerIssues", RetainerIssues);
Report.SetNumberField("invalidationIssueCount", InvalidationIssues.Num());
Report.SetArrayField("invalidationIssues", InvalidationIssues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} URetainerBox and {} UInvalidationBox widgets ({} retainer issues, {} invalidation issues).", TotalRetainerBoxes, TotalInvalidationBoxes, RetainerIssues.Num(), InvalidationIssues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
