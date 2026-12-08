/**
 * @version v1
 * @summary Detects non-default active modes in GLevelEditorModeTools and safely switches the viewport back to Default Select mode.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * switch-editor-mode-safely-to-default-select
 */
/**
 * @begin switch-editor-mode-safely-to-default-select
 * @summary Deactivates lingering Landscape, Foliage, Modeling, or Fracture modes via FEditorModeTools and activates EM_Default safely.
 * @topic CodeMode
 */
TArray<FEditorModeStateInfo> BeforeModes;
EditorModeInternals::GetActiveModes(BeforeModes);

FJsonArray DeactivatedModes;
for (int32 Idx = 0; Idx < BeforeModes.Num(); ++Idx)
{
	FString ModeId = BeforeModes[Idx].ModeId;
	if (ModeId == "EM_Default")
	{
		continue;
	}

	bool bDeactivated = EditorModeInternals::DeactivateMode(FName(ModeId));
	FJsonObject Item;
	Item.SetStringField("modeId", ModeId);
	Item.SetBoolField("deactivated", bDeactivated);
	DeactivatedModes.AddObject(Item);
}

bool bDefaultActive = EditorModeInternals::ActivateDefaultMode();

TArray<FEditorModeStateInfo> AfterModes;
EditorModeInternals::GetActiveModes(AfterModes);

FJsonObject Report;
Report.SetNumberField("beforeModeCount", BeforeModes.Num());
Report.SetNumberField("deactivatedCount", DeactivatedModes.Num());
Report.SetBoolField("defaultModeActivated", bDefaultActive);
Report.SetNumberField("afterModeCount", AfterModes.Num());
Report.SetArrayField("deactivatedModes", DeactivatedModes);

UE_LOGFMT(LogAngelscript, Log, "Switched editor mode safely: deactivated {} non-default modes, defaultModeActivated={}.", DeactivatedModes.Num(), bDefaultActive);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
