/**
 * @version v1
 * @summary Audits field of view and near/far clip plane settings across all open editor viewport clients to detect Z-fighting or distortion risks.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * check-viewport-camera-fov-clip-planes
 */
/**
 * @begin check-viewport-camera-fov-clip-planes
 * @summary Inspects every FLevelEditorViewportClient in GEditor for extreme FOV values or dangerously small near clip planes.
 * @topic CodeMode
 */
TArray<FLevelEditorViewportClient> Clients = EditorViewport::GetAllLevelViewportClients();
if (Clients.Num() == 0)
{
	Throw("No level editor viewport clients are currently registered.");
}

FJsonArray ViewportAudits;
int32 WarningCount = 0;
const float32 MinRecommendedNearClip = 3.0f;
const float32 MinRecommendedFov = 30.0f;
const float32 MaxRecommendedFov = 110.0f;

for (int32 Index = 0; Index < Clients.Num(); ++Index)
{
	FLevelEditorViewportClient Client = Clients[Index];
	if (Client == nullptr)
	{
		continue;
	}

	float32 Fov = Client.ViewFOV;
	float32 NearClip = Client.GetNearClipPlane();
	float32 FarClipOverride = Client.OverrideFarClipPlane;
	bool bPerspective = Client.IsPerspective();

	bool bLowNearClip = NearClip < MinRecommendedNearClip;
	bool bExtremeFov = bPerspective && (Fov < MinRecommendedFov || Fov > MaxRecommendedFov);
	if (bLowNearClip || bExtremeFov)
	{
		WarningCount += 1;
	}

	FJsonObject Item;
	Item.SetNumberField("viewportIndex", Index);
	Item.SetBoolField("isPerspective", bPerspective);
	Item.SetNumberField("viewFov", Fov);
	Item.SetNumberField("nearClipPlane", NearClip);
	Item.SetNumberField("farClipOverride", FarClipOverride);
	Item.SetBoolField("lowNearClipRisk", bLowNearClip);
	Item.SetBoolField("extremeFovRisk", bExtremeFov);
	ViewportAudits.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("viewportCount", Clients.Num());
Report.SetNumberField("warningCount", WarningCount);
Report.SetArrayField("viewports", ViewportAudits);

if (WarningCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} editor viewport(s) with FOV or near-clip plane warnings.", WarningCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} editor viewports passed FOV and clip-plane checks.", Clients.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
