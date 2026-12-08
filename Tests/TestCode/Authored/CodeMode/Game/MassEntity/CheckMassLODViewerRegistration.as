/**
 * @version v1
 * @summary Validates UMassLODSubsystem registered viewers to detect missing cameras, stale handles, or zero-viewer worlds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassCrowd
 *
 * check-mass-lod-viewer-registration
 */
/**
 * @begin check-mass-lod-viewer-registration
 * @summary Inspects every FViewerInfo registered in UMassLODSubsystem for valid actor pointers, streaming radii, and FOV sanity.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Mass LOD viewer audit.");
}

UMassLODSubsystem LODSubsystem = MassCrowdDebug::GetLODSubsystem(World);
if (LODSubsystem == nullptr)
{
	Throw("UMassLODSubsystem is not initialized in this world.");
}

TArray<FMassLODViewerAuditInfo> Viewers;
MassCrowdDebug::GetRegisteredViewers(LODSubsystem, Viewers);

FJsonArray InvalidViewers;
int32 ValidViewerCount = 0;

for (int32 Index = 0; Index < Viewers.Num(); ++Index)
{
	FMassLODViewerAuditInfo Viewer = Viewers[Index];
	bool bStaleOwner = !Viewer.bHasValidActor;
	bool bInvalidFOV = Viewer.FOVDegrees <= 5.0f || Viewer.FOVDegrees > 175.0f;
	bool bZeroStreamingRadius = Viewer.StreamingRadius <= 0.0f;

	if (bStaleOwner || bInvalidFOV || bZeroStreamingRadius)
	{
		FJsonObject Item;
		Item.SetStringField("viewerHandle", Viewer.HandleLabel);
		Item.SetBoolField("hasValidActor", Viewer.bHasValidActor);
		Item.SetNumberField("fovDegrees", Viewer.FOVDegrees);
		Item.SetNumberField("streamingRadius", Viewer.StreamingRadius);
		InvalidViewers.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Mass LOD viewer {} is invalid: validActor={}, FOV={}.", Viewer.HandleLabel, Viewer.bHasValidActor, Viewer.FOVDegrees);
	}
	else
	{
		ValidViewerCount += 1;
	}
}

if (Viewers.Num() == 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "UMassLODSubsystem has zero registered viewers; all crowd entities may remain Off LOD.");
}

FJsonObject Report;
Report.SetNumberField("registeredViewerCount", Viewers.Num());
Report.SetNumberField("validViewerCount", ValidViewerCount);
Report.SetNumberField("invalidViewerCount", InvalidViewers.Num());
Report.SetArrayField("invalidViewers", InvalidViewers);

UE_LOGFMT(LogAngelscript, Log, "Mass LOD viewer audit: {}/{} valid viewers, {} invalid.", ValidViewerCount, Viewers.Num(), InvalidViewers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
