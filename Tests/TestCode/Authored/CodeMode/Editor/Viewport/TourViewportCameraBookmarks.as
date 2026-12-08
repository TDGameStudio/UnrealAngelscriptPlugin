/**
 * @version v1
 * @summary Tours all saved editor viewport camera bookmarks, measures travel distances between consecutive stops, and restores the original camera pose.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * tour-viewport-camera-bookmarks
 */
/**
 * @begin tour-viewport-camera-bookmarks
 * @summary Iterates saved bookmarks on the active perspective FLevelEditorViewportClient, logs pose deltas, and restores the starting camera transform.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for camera bookmark tour.");
}

FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective level viewport client found.");
}

FVector InitialLocation = ActiveViewport.GetViewLocation();
FRotator InitialRotation = ActiveViewport.GetViewRotation();

FJsonArray StopsArray;
FVector PreviousLocation = InitialLocation;
float64 TotalTravelDistance = 0.0;
int32 ActiveBookmarkCount = 0;

const int32 MaxBookmarkSlots = 10;
for (int32 SlotIndex = 0; SlotIndex < MaxBookmarkSlots; ++SlotIndex)
{
	FBookmarkJumpToSettings JumpSettings;
	if (!ActiveViewport.IsBookmarkSet(SlotIndex))
	{
		continue;
	}

	ActiveViewport.JumpToBookmark(SlotIndex, JumpSettings);
	FVector StopLocation = ActiveViewport.GetViewLocation();
	FRotator StopRotation = ActiveViewport.GetViewRotation();
	float64 SegmentDistance = StopLocation.Distance(PreviousLocation);
	if (ActiveBookmarkCount > 0)
	{
		TotalTravelDistance += SegmentDistance;
	}

	FJsonObject StopEntry;
	StopEntry.SetNumberField("slot", SlotIndex);
	StopEntry.SetNumberField("x", StopLocation.X);
	StopEntry.SetNumberField("y", StopLocation.Y);
	StopEntry.SetNumberField("z", StopLocation.Z);
	StopEntry.SetNumberField("pitch", StopRotation.Pitch);
	StopEntry.SetNumberField("yaw", StopRotation.Yaw);
	StopEntry.SetNumberField("segmentDistanceCm", SegmentDistance);
	StopsArray.AddObject(StopEntry);

	PreviousLocation = StopLocation;
	ActiveBookmarkCount += 1;
}

ActiveViewport.SetViewLocation(InitialLocation);
ActiveViewport.SetViewRotation(InitialRotation);
ActiveViewport.Invalidate();

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("activeBookmarks", ActiveBookmarkCount);
Report.SetNumberField("totalTravelDistanceCm", TotalTravelDistance);
Report.SetBoolField("restoredInitialPose", true);
Report.SetArrayField("stops", StopsArray);

UE_LOGFMT(LogAngelscript, Log, "Completed bookmark tour across {} slots in {} (total path {} cm).", ActiveBookmarkCount, World.GetName(), TotalTravelDistance);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
