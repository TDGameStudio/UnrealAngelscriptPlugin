/**
 * @version v1
 * @summary Spawns a 3-camera dialogue shot/reverse-shot CineCameraActor rig (OTS A, OTS B, Master Two-Shot) framed around two tagged speakers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 * @topic Cap:EditorWorkflow
 *
 * spawn-multi-camera-dialogue-shot-reverse-shot-rig
 */
/**
 * @begin spawn-multi-camera-dialogue-shot-reverse-shot-rig
 * @summary Locates SpeakerA and SpeakerB actors in the editor world and spawns three ACineCameraActors with 180-degree rule framing, focal length, and aperture settings.
 * @topic CodeMode
 */
UWorld EditorWorld = GetCurrentWorld();
if (EditorWorld == nullptr)
{
	Throw("No active editor world is loaded.");
}

TArray<AActor> SpeakerAList;
GetAllActorsOfClassWithTag(n"DialogueSpeakerA", SpeakerAList);
TArray<AActor> SpeakerBList;
GetAllActorsOfClassWithTag(n"DialogueSpeakerB", SpeakerBList);

if (SpeakerAList.Num() == 0 || SpeakerBList.Num() == 0)
{
	Throw("Expected actors tagged DialogueSpeakerA and DialogueSpeakerB in the current level.");
}

AActor SpeakerA = SpeakerAList[0];
AActor SpeakerB = SpeakerBList[0];

FVector PosA = SpeakerA.GetActorLocation() + FVector(0.0, 0.0, 155.0);
FVector PosB = SpeakerB.GetActorLocation() + FVector(0.0, 0.0, 155.0);
FVector AxisAB = (PosB - PosA).GetSafeNormal();
FVector MidPoint = (PosA + PosB) * 0.5;
FVector SideNormal = FVector::CrossProduct(FVector::UpVector, AxisAB).GetSafeNormal();

TArray<FString> CamLabels;
CamLabels.Add("CineCam_OTS_SpeakerA");
CamLabels.Add("CineCam_OTS_SpeakerB");
CamLabels.Add("CineCam_Master_TwoShot");

TArray<FVector> CamLocations;
CamLocations.Add(PosB + AxisAB * 135.0 + SideNormal * 55.0 + FVector(0.0, 0.0, 8.0));
CamLocations.Add(PosA - AxisAB * 135.0 + SideNormal * 55.0 + FVector(0.0, 0.0, 8.0));
CamLocations.Add(MidPoint + SideNormal * 260.0 + FVector(0.0, 0.0, 12.0));

TArray<FVector> LookTargets;
LookTargets.Add(PosA);
LookTargets.Add(PosB);
LookTargets.Add(MidPoint);

TArray<float> FocalLengths;
FocalLengths.Add(50.0f);
FocalLengths.Add(50.0f);
FocalLengths.Add(35.0f);

FJsonArray SpawnedCams;
for (int32 Index = 0; Index < CamLabels.Num(); ++Index)
{
	FRotator AimRot = (LookTargets[Index] - CamLocations[Index]).Rotation();
	ACineCameraActor Cam = SpawnActor(ACineCameraActor::StaticClass(), CamLocations[Index], AimRot);
	if (Cam == nullptr)
	{
		Warning(f"Failed to spawn {CamLabels[Index]}.");
		continue;
	}

	Cam.SetActorLabel(CamLabels[Index]);
	Cam.Tags.Add(n"DialogueCameraRig");

	UCineCameraComponent CineComp = Cam.GetCineCameraComponent();
	if (CineComp != nullptr)
	{
		CineComp.CurrentFocalLength = FocalLengths[Index];
		CineComp.CurrentAperture = 2.8f;
		CineComp.FocusSettings.FocusMethod = ECameraFocusMethod::Manual;
		CineComp.FocusSettings.ManualFocusDistance = float(CamLocations[Index].Distance(LookTargets[Index]));
	}

	FJsonObject CamJson;
	CamJson.SetStringField("label", CamLabels[Index]);
	CamJson.SetNumberField("focalLengthMm", FocalLengths[Index]);
	CamJson.SetNumberField("focusDistanceCm", CamLocations[Index].Distance(LookTargets[Index]));
	SpawnedCams.AddObject(CamJson);
}

FJsonObject Report;
Report.SetStringField("speakerA", SpeakerA.GetActorNameOrLabel());
Report.SetStringField("speakerB", SpeakerB.GetActorNameOrLabel());
Report.SetNumberField("spawnedCameraCount", SpawnedCams.Num());
Report.SetArrayField("cameras", SpawnedCams);

Log(f"Spawned {SpawnedCams.Num()}-camera dialogue shot/reverse-shot rig on the same 180-degree axis side.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
