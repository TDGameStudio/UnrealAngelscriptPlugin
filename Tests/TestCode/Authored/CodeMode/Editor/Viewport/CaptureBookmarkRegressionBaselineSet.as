/**
 * @version v1
 * @summary Captures deterministic Lit-mode regression baseline screenshots across all configured level camera bookmarks under locked EV100 exposure.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * capture-bookmark-regression-baseline-set
 */
/**
 * @begin capture-bookmark-regression-baseline-set
 * @summary Walks every set camera bookmark in the level with VMI_Lit and fixed EV100 exposure, queueing FScreenshotRequest baselines and restoring state.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for bookmark regression capture.");
}

FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client found.");
}

FVector SavedLoc = ActiveViewport.GetViewLocation();
FRotator SavedRot = ActiveViewport.GetViewRotation();
EViewModeIndex SavedMode = ActiveViewport.GetViewMode();
bool bSavedFixedExposure = ActiveViewport.ExposureSettings.bFixed;
float32 SavedEv100 = ActiveViewport.ExposureSettings.FixedEV100;

ActiveViewport.SetViewMode(EViewModeIndex::VMI_Lit);
ActiveViewport.ExposureSettings.bFixed = true;
ActiveViewport.ExposureSettings.FixedEV100 = 0.0f;

FString BaselineDir = FPaths::ProjectSavedDir() + "VisualQA/Baselines/" + World.GetName() + "/";
FJsonArray CapturedSlots;

for (int32 Slot = 0; Slot < 10; ++Slot)
{
	if (!ActiveViewport.IsBookmarkSet(Slot))
	{
		continue;
	}

	FBookmarkJumpToSettings JumpSettings;
	ActiveViewport.JumpToBookmark(Slot, JumpSettings);
	ActiveViewport.Invalidate();

	FString ShotFile = BaselineDir + FString::Format("Bookmark_{}.png", Slot);
	FScreenshotRequest::RequestScreenshot(ShotFile, false, false);

	FJsonObject Entry;
	Entry.SetNumberField("bookmarkSlot", Slot);
	Entry.SetStringField("filePath", ShotFile);
	CapturedSlots.AddObject(Entry);
}

ActiveViewport.SetViewLocation(SavedLoc);
ActiveViewport.SetViewRotation(SavedRot);
ActiveViewport.SetViewMode(SavedMode);
ActiveViewport.ExposureSettings.bFixed = bSavedFixedExposure;
ActiveViewport.ExposureSettings.FixedEV100 = SavedEv100;
ActiveViewport.Invalidate();

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("capturedBookmarks", CapturedSlots.Num());
Report.SetStringField("baselineDir", BaselineDir);
Report.SetArrayField("captures", CapturedSlots);

FFileHelper::SaveStringToFile(Report.SaveToString(false), BaselineDir + "baseline_manifest.json");
UE_LOGFMT(LogAngelscript, Log, "Queued {} bookmark regression screenshots for {}.", CapturedSlots.Num(), World.GetName());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
