/**
 * @version v1
 * @summary Audit UNamedSlot widgets across UWidgetBlueprint inheritance chains to detect shadowed slot names and empty unexposed slots.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-named-slot-unbound-and-duplicate-names
 */
/**
 * @begin check-named-slot-unbound-and-duplicate-names
 * @summary Inspects UNamedSlot declarations in WidgetTree and parent WidgetBlueprints to flag shadowed slot names and unexposed slot configurations.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/UI"), Assets, true);

FJsonObject Report;
FJsonArray ShadowedSlots;
FJsonArray NonExposedSlots;
int32 TotalNamedSlots = 0;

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

	TArray<FName> ParentSlotNames = UMGAudit::GetInheritedNamedSlotNames(WidgetBP);
	TArray<UWidget> AllWidgets;
	Tree.GetAllWidgets(AllWidgets);

	for (int32 WIdx = 0; WIdx < AllWidgets.Num(); ++WIdx)
	{
		UNamedSlot NamedSlot = Cast<UNamedSlot>(AllWidgets[WIdx]);
		if (NamedSlot == nullptr)
		{
			continue;
		}

		TotalNamedSlots += 1;
		FName SlotFName = NamedSlot.GetFName();
		if (ParentSlotNames.Contains(SlotFName))
		{
			FJsonObject Shadowed;
			Shadowed.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			Shadowed.SetStringField("slotName", SlotFName.ToString());
			ShadowedSlots.AddObject(Shadowed);
		}

		if (!NamedSlot.bExposeOnInstanceOnly && NamedSlot.GetChildrenCount() == 0)
		{
			FJsonObject EmptySlot;
			EmptySlot.SetStringField("assetPath", Assets[Idx].PackageName.ToString());
			EmptySlot.SetStringField("slotName", SlotFName.ToString());
			NonExposedSlots.AddObject(EmptySlot);
		}
	}
}

Report.SetNumberField("totalNamedSlots", TotalNamedSlots);
Report.SetNumberField("shadowedSlotCount", ShadowedSlots.Num());
Report.SetArrayField("shadowedSlots", ShadowedSlots);
Report.SetNumberField("emptyNonExposedSlotCount", NonExposedSlots.Num());
Report.SetArrayField("emptyNonExposedSlots", NonExposedSlots);

UE_LOGFMT(LogAngelscript, Log, "Audited {} UNamedSlot widgets ({} shadowed parent slots, {} empty non-exposed slots).", TotalNamedSlots, ShadowedSlots.Num(), NonExposedSlots.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
