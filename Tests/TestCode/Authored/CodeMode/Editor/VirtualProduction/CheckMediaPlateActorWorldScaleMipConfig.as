/**
 * @version v1
 * @summary Audits AMediaPlate actors in the active editor world for missing playlists, disabled mip generation, and extreme aspect ratios.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MediaTakeRecorder
 *
 * check-media-plate-actor-world-scale-mip-config
 */
/**
 * @begin check-media-plate-actor-world-scale-mip-config
 * @summary Scans level AMediaPlate actors to check UMediaPlateComponent playlist assignments, mipmap flags, and aspect ratio sanity.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

float32 MinAspectRatio = 0.5f;
float32 MaxAspectRatio = 4.0f;

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray PlateViolations;
int32 InspectedPlates = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || !MediaAudit::IsMediaPlateActor(Actor))
	{
		continue;
	}

	InspectedPlates += 1;
	bool bHasMediaPlaylist = MediaAudit::HasMediaPlatePlaylist(Actor);
	bool bMipGenEnabled = MediaAudit::IsMediaPlateMipGenEnabled(Actor);
	float32 AspectRatio = MediaAudit::GetMediaPlateAspectRatio(Actor);
	bool bAutoPlay = MediaAudit::IsMediaPlateAutoPlay(Actor);

	if (!bHasMediaPlaylist || !bMipGenEnabled || AspectRatio < MinAspectRatio || AspectRatio > MaxAspectRatio)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetBoolField("hasMediaPlaylist", bHasMediaPlaylist);
		Entry.SetBoolField("mipGenEnabled", bMipGenEnabled);
		Entry.SetNumberField("aspectRatio", AspectRatio);
		Entry.SetBoolField("autoPlay", bAutoPlay);
		PlateViolations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedMediaPlates", InspectedPlates);
Report.SetNumberField("violationCount", PlateViolations.Num());
Report.SetArrayField("plateViolations", PlateViolations);

if (PlateViolations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "MediaPlate audit flagged {} plates with missing playlists, disabled mipmaps, or bad aspect ratios.", PlateViolations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} AMediaPlate actors with valid playlists, mipmaps, and aspect ratios.", InspectedPlates);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
