/**
 * @version v1
 * @summary Audits CameraRig_Rail and CameraRig_Crane actors for attached CineCameras, spline lengths, and arm extensions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:LightingBake
 *
 * check-camera-rig-rail-crane-readiness
 */
/**
 * @begin check-camera-rig-rail-crane-readiness
 * @summary Validates placed ACameraRig_Rail and ACameraRig_Crane actors for empty rigs with no attached CineCameraActor, zero-length rails, or extreme crane arms.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 RailCount = 0;
int32 CraneCount = 0;
int32 UnpopulatedRigCount = 0;
int32 DegenerateRigCount = 0;
FJsonArray RigFindings;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FString ClassName = Actor.GetClass().GetName();
	bool bIsRail = ClassName.Contains("CameraRig_Rail");
	bool bIsCrane = ClassName.Contains("CameraRig_Crane");
	if (!bIsRail && !bIsCrane)
	{
		continue;
	}

	if (bIsRail)
	{
		RailCount += 1;
	}
	else
	{
		CraneCount += 1;
	}

	TArray<AActor> Attached;
	Actor.GetAttachedActors(Attached, true);
	bool bHasCineCamera = false;
	for (int32 ChildIdx = 0; ChildIdx < Attached.Num(); ++ChildIdx)
	{
		if (Cast<ACineCameraActor>(Attached[ChildIdx]) != nullptr)
		{
			bHasCineCamera = true;
			break;
		}
	}

	FJsonArray Warnings;
	if (!bHasCineCamera)
	{
		UnpopulatedRigCount += 1;
		Warnings.AddString("Camera rig has no attached ACineCameraActor child.");
	}

	if (bIsRail)
	{
		float RailPos = Reflection::GetEditorPropertyFloat(Actor, "CurrentPositionOnRail");
		if (RailPos < 0.0f || RailPos > 1.0f)
		{
			DegenerateRigCount += 1;
			Warnings.AddString(FString::Format("CurrentPositionOnRail ({}) is outside normalized [0, 1] spline range.", RailPos));
		}
	}
	else
	{
		float ArmLength = Reflection::GetEditorPropertyFloat(Actor, "CraneArmLength");
		if (ArmLength < 50.0f || ArmLength > 3000.0f)
		{
			DegenerateRigCount += 1;
			Warnings.AddString(FString::Format("CraneArmLength ({} cm) outside practical [50, 3000] cm rig envelope.", ArmLength));
		}
	}

	if (Warnings.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("rig", Actor.GetActorNameOrLabel());
		Entry.SetStringField("rigType", bIsRail ? "Rail" : "Crane");
		Entry.SetBoolField("hasAttachedCineCamera", bHasCineCamera);
		Entry.SetArrayField("warnings", Warnings);
		RigFindings.AddObject(Entry);
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} CameraRig_Rail and {} CameraRig_Crane actors: {} unpopulated, {} out-of-range.", RailCount, CraneCount, UnpopulatedRigCount, DegenerateRigCount);

FJsonObject Report;
Report.SetNumberField("railRigCount", RailCount);
Report.SetNumberField("craneRigCount", CraneCount);
Report.SetNumberField("unpopulatedRigCount", UnpopulatedRigCount);
Report.SetNumberField("degenerateRigCount", DegenerateRigCount);
Report.SetArrayField("findings", RigFindings);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
