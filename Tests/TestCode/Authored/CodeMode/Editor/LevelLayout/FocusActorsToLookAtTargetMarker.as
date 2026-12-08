/**
 * @version v1
 * @summary Aims all tagged stage lights or camera actors directly toward a focal target marker actor in the level.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * focus-actors-to-look-at-target-marker
 */
/**
 * @begin focus-actors-to-look-at-target-marker
 * @summary Locates the LookAtTarget marker and rotates every StageAimed actor to face it using a normalized direction vector.
 * @topic CodeMode
 */
TArray<AActor> Targets;
GetAllActorsOfClassWithTag(FName("LookAtTarget"), Targets);

TArray<AActor> AimedActors;
GetAllActorsOfClassWithTag(FName("StageAimed"), AimedActors);

FJsonObject Report;

if (Targets.Num() == 0 || Targets[0] == nullptr)
{
	UE_LOGFMT(LogAngelscript, Warning, "No actor tagged LookAtTarget was found in the current world.");
	Report.SetBoolField("targetFound", false);
	Report.SetNumberField("aimedCount", 0);
	CodeMode::SetResultJson(Report.SaveToString(false));
}
else
{
	AActor FocalTarget = Targets[0];
	FVector FocalPoint = FocalTarget.GetActorLocation();
	int32 AimedCount = 0;
	FJsonArray AimedList;

	for (int32 Index = 0; Index < AimedActors.Num(); ++Index)
	{
		AActor Actor = AimedActors[Index];
		if (Actor == nullptr || Actor == FocalTarget)
		{
			continue;
		}

		FVector Direction = FocalPoint - Actor.GetActorLocation();
		if (Direction.IsNearlyZero())
		{
			continue;
		}

		FRotator LookRot = Direction.GetSafeNormal().Rotation();
		LookRot.Roll = 0.0;

		Actor.Modify();
		{ USceneComponent _Root = Actor.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldRotation(LookRot, false, _Sweep, true); } }
		AimedCount += 1;

		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("pitchDeg", LookRot.Pitch);
		Entry.SetNumberField("yawDeg", LookRot.Yaw);
		AimedList.AddObject(Entry);
	}

	Report.SetBoolField("targetFound", true);
	Report.SetStringField("targetActor", FocalTarget.GetActorNameOrLabel());
	Report.SetNumberField("aimedCount", AimedCount);
	Report.SetArrayField("aimedActors", AimedList);

	UE_LOGFMT(LogAngelscript, Log, "Aimed {} StageAimed actors toward focal target {}.", AimedCount, FocalTarget.GetActorNameOrLabel());
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
