/**
 * @version v1
 * @summary Audits AMediaPlate actors in the level to ensure EXR and log video plates have valid OpenColorIO input transforms assigned.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:OpenColorIO
 * @topic Cap:MediaTakeRecorder
 *
 * check-media-plate-ocio-input-transform-assign
 */
/**
 * @begin check-media-plate-ocio-input-transform-assign
 * @summary Inspects FOpenColorIOColorConversionSettings on level AMediaPlate actors to catch uncalibrated pass-through plates or missing OCIO assets.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray UncalibratedPlates;
int32 InspectedPlates = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || !MediaAudit::IsMediaPlateActor(Actor))
	{
		continue;
	}

	InspectedPlates += 1;
	bool bOcioApplied = OcioAudit::IsMediaPlateOcioEnabled(Actor);
	FString ConfigPath = OcioAudit::GetMediaPlateOcioConfigPath(Actor);
	FString SourceSpace = OcioAudit::GetMediaPlateOcioSourceSpace(Actor);
	FString DestSpace = OcioAudit::GetMediaPlateOcioDestinationSpace(Actor);

	if (!bOcioApplied || ConfigPath.IsEmpty() || SourceSpace.IsEmpty() || DestSpace.IsEmpty())
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetBoolField("ocioEnabled", bOcioApplied);
		Entry.SetStringField("configPath", ConfigPath);
		Entry.SetStringField("sourceSpace", SourceSpace);
		Entry.SetStringField("destinationSpace", DestSpace);
		UncalibratedPlates.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedMediaPlates", InspectedPlates);
Report.SetNumberField("uncalibratedPlateCount", UncalibratedPlates.Num());
Report.SetArrayField("uncalibratedPlates", UncalibratedPlates);

if (UncalibratedPlates.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "MediaPlate OCIO audit flagged {} plates missing OpenColorIO input conversion settings.", UncalibratedPlates.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} AMediaPlate actors with valid OpenColorIO input color transforms.", InspectedPlates);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
