/**
 * @version v1
 * @summary Levels tagged upright props such as lampposts and pillars by zeroing out accidental pitch and roll tilt.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * zero-out-pitch-and-roll-rotations
 */
/**
 * @begin zero-out-pitch-and-roll-rotations
 * @summary Finds UprightProp actors tilted beyond 0.5 degrees on pitch or roll and resets them upright while keeping their yaw intact.
 * @topic CodeMode
 */
TArray<AActor> UprightProps;
GetAllActorsOfClassWithTag(FName("UprightProp"), UprightProps);

float64 TiltThresholdDeg = 0.5;
int32 LeveledCount = 0;
FJsonArray LeveledActors;

for (int32 Index = 0; Index < UprightProps.Num(); ++Index)
{
	AActor Prop = UprightProps[Index];
	if (Prop == nullptr)
	{
		continue;
	}

	FRotator Rot = Prop.GetActorRotation();
	if (FMath::Abs(Rot.Pitch) <= TiltThresholdDeg && FMath::Abs(Rot.Roll) <= TiltThresholdDeg)
	{
		continue;
	}

	FRotator CleanRot(0.0, Rot.Yaw, 0.0);
	Prop.Modify();
	{ USceneComponent _Root = Prop.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldRotation(CleanRot, false, _Sweep, true); } }
	LeveledCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("actor", Prop.GetActorNameOrLabel());
	Entry.SetNumberField("oldPitch", Rot.Pitch);
	Entry.SetNumberField("oldRoll", Rot.Roll);
	Entry.SetNumberField("preservedYaw", Rot.Yaw);
	LeveledActors.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("candidateCount", UprightProps.Num());
Report.SetNumberField("leveledCount", LeveledCount);
Report.SetNumberField("tiltThresholdDeg", TiltThresholdDeg);
Report.SetArrayField("leveledActors", LeveledActors);

UE_LOGFMT(LogAngelscript, Log, "Leveled {} upright props by clearing pitch and roll tilt.", LeveledCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
