/**
 * @version v1
 * @summary Projects tagged landmark actors into active viewport screen coordinates and verifies whether each landmark falls inside title-safe margins.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * verify-world-to-screen-projection-bounds
 */
/**
 * @begin verify-world-to-screen-projection-bounds
 * @summary Uses FSceneView::WorldToPixel on tagged Waypoint actors to flag landmarks clipped off-screen or outside the 10 percent title-safe zone.
 * @topic CodeMode
 */
FLevelEditorViewportClient ActiveViewport = EditorViewport::GetActivePerspectiveClient();
if (ActiveViewport == nullptr)
{
	Throw("No active perspective viewport client available for projection checks.");
}

FIntPoint ViewportSize = ActiveViewport.GetViewportSizeXY();
if (ViewportSize.X <= 0 || ViewportSize.Y <= 0)
{
	Throw("Active viewport has invalid pixel dimensions.");
}

TArray<AActor> Landmarks;
GetAllActorsOfClassWithTag(FName("Waypoint"), Landmarks);

const float64 MarginRatio = 0.10;
float64 SafeMinX = float64(ViewportSize.X) * MarginRatio;
float64 SafeMaxX = float64(ViewportSize.X) * (1.0 - MarginRatio);
float64 SafeMinY = float64(ViewportSize.Y) * MarginRatio;
float64 SafeMaxY = float64(ViewportSize.Y) * (1.0 - MarginRatio);

int32 InSafeZoneCount = 0;
int32 OffScreenCount = 0;
FJsonArray ProjectedItems;

for (int32 Index = 0; Index < Landmarks.Num(); ++Index)
{
	AActor Landmark = Landmarks[Index];
	if (Landmark == nullptr)
	{
		continue;
	}

	FVector2D ScreenPos;
	bool bProjected = EditorViewport::ProjectWorldToPixel(ActiveViewport, Landmark.GetActorLocation(), ScreenPos);
	bool bOnScreen = bProjected && ScreenPos.X >= 0.0 && ScreenPos.X <= float64(ViewportSize.X) && ScreenPos.Y >= 0.0 && ScreenPos.Y <= float64(ViewportSize.Y);
	bool bInSafeZone = bOnScreen && ScreenPos.X >= SafeMinX && ScreenPos.X <= SafeMaxX && ScreenPos.Y >= SafeMinY && ScreenPos.Y <= SafeMaxY;

	if (bInSafeZone)
	{
		InSafeZoneCount += 1;
	}
	else if (!bOnScreen)
	{
		OffScreenCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Landmark.GetActorNameOrLabel());
	Entry.SetBoolField("projectedInFront", bProjected);
	Entry.SetBoolField("onScreen", bOnScreen);
	Entry.SetBoolField("inTitleSafeZone", bInSafeZone);
	Entry.SetNumberField("pixelX", ScreenPos.X);
	Entry.SetNumberField("pixelY", ScreenPos.Y);
	ProjectedItems.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("viewportWidth", ViewportSize.X);
Report.SetNumberField("viewportHeight", ViewportSize.Y);
Report.SetNumberField("landmarksChecked", Landmarks.Num());
Report.SetNumberField("inTitleSafeCount", InSafeZoneCount);
Report.SetNumberField("offScreenCount", OffScreenCount);
Report.SetArrayField("landmarks", ProjectedItems);

UE_LOGFMT(LogAngelscript, Log, "Projected {} Waypoint actor(s): {} in title-safe zone, {} off-screen.", Landmarks.Num(), InSafeZoneCount, OffScreenCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
