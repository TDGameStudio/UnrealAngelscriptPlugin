/**
 * @version v1
 * @summary Verifies hover tooltip localization and synthetic drag-and-drop inventory equipping using SlateInspector.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-drag-drop-hover-tooltip-slate-inspector
 */
/**
 * @begin verify-drag-drop-hover-tooltip-slate-inspector
 * @summary Verifies hover tooltip localization and synthetic drag-and-drop inventory equipping using SlateInspector.
 * @topic CodeMode
 */
if (!FSlateApplication::IsInitialized())
{
	Throw("FSlateApplication is not initialized.");
}

SWidget SourceSlot = SlateInspector::FindWidgetByTag(FName("Slot_Backpack_0"));
SWidget TargetEquipSlot = SlateInspector::FindWidgetByTag(FName("Slot_Equip_MainHand"));
if (SourceSlot == nullptr || TargetEquipSlot == nullptr)
{
	Throw("Inventory backpack slot or equipment target slot not found in Slate tree.");
}

SlateInspector::HoverWidget(SourceSlot);
bool bTooltipShown = SlateInspector::WaitForActiveToolTip(1.0f);
FString TooltipText = SlateInspector::GetActiveToolTipText();
bool bTooltipHasMissingKey = TooltipText.Contains("<MISSING STRING TABLE ENTRY>") || TooltipText.IsEmpty();

FVector2D StartCenter = SourceSlot.GetPaintSpaceGeometry().GetAbsolutePositionAtCoordinates(FVector2D(0.5f, 0.5f));
FVector2D EndCenter = TargetEquipSlot.GetPaintSpaceGeometry().GetAbsolutePositionAtCoordinates(FVector2D(0.5f, 0.5f));

bool bDragCompleted = SlateInspector::PerformDragAndDrop(StartCenter, EndCenter, 10);
bool bStillDragDropping = FSlateApplication::Get().IsDragDropping();
FString EquippedLabelAfter = SlateInspector::GetWidgetText(TargetEquipSlot);

FJsonObject Report;
Report.SetBoolField("tooltipShownOnHover", bTooltipShown);
Report.SetStringField("tooltipPreview", TooltipText.Left(64));
Report.SetBoolField("tooltipMissingLocalization", bTooltipHasMissingKey);
Report.SetBoolField("dragAndDropCompleted", bDragCompleted);
Report.SetBoolField("stuckInDragDropState", bStillDragDropping);
Report.SetStringField("targetSlotTextAfterDrop", EquippedLabelAfter);

CodeMode::SetResultJson(Report.SaveToString(false));
UE_LOGFMT(LogAngelscript, Log, "SlateInspector drag-drop verification: tooltipShown={}, dragCompleted={}, stuckDrag={}.", bTooltipShown, bDragCompleted, bStillDragDropping);
/** @end */
