/**
 * @version v1
 * @summary Audits AAmbientSound actors in the current editor level for missing sound assets and duplicate overlapping placements.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-level-ambient-sound-actors-rad-overlap
 */
/**
 * @begin check-level-ambient-sound-actors-rad-overlap
 * @summary Inspects all AAmbientSound actors in the active world to report null sound assignments and identical emitters within 200 cm.
 * @topic CodeMode
 */
float DuplicateDistanceCm = 200.0;
TArray<AAmbientSound> AmbientActors;
GetAllActorsOfClass(AmbientActors);

FJsonArray NullSoundActors;
FJsonArray DuplicatePairs;
TArray<FVector> ActorLocations;
TArray<FString> SoundPaths;
TArray<FString> ActorLabels;

for (int32 Index = 0; Index < AmbientActors.Num(); ++Index)
{
	AAmbientSound Actor = AmbientActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	UAudioComponent AudioComp = UAudioComponent::Get(Actor);
	if (AudioComp == nullptr)
	{
		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetStringField("issue", "MissingAudioComponent");
		NullSoundActors.AddObject(Entry);
		continue;
	}

	ActorLocations.Add(Actor.GetActorLocation());
	SoundPaths.Add(AudioComp.GetName().ToString());
	ActorLabels.Add(Actor.GetActorNameOrLabel());
}

for (int32 FirstIdx = 0; FirstIdx < ActorLocations.Num(); ++FirstIdx)
{
	for (int32 SecondIdx = FirstIdx + 1; SecondIdx < ActorLocations.Num(); ++SecondIdx)
	{
		if (SoundPaths[FirstIdx] != SoundPaths[SecondIdx])
		{
			continue;
		}

		float Dist = ActorLocations[FirstIdx].Distance(ActorLocations[SecondIdx]);
		if (Dist <= DuplicateDistanceCm)
		{
			FJsonObject Pair;
			Pair.SetStringField("actorA", ActorLabels[FirstIdx]);
			Pair.SetStringField("actorB", ActorLabels[SecondIdx]);
			Pair.SetStringField("soundAsset", SoundPaths[FirstIdx]);
			Pair.SetNumberField("distanceCm", Dist);
			DuplicatePairs.AddObject(Pair);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalAmbientSoundActors", AmbientActors.Num());
Report.SetNumberField("nullSoundCount", NullSoundActors.Num());
Report.SetNumberField("overlappingDuplicateCount", DuplicatePairs.Num());
Report.SetArrayField("nullSoundActors", NullSoundActors);
Report.SetArrayField("overlappingDuplicates", DuplicatePairs);

UE_LOGFMT(LogAngelscript, Log, "Audited {} AAmbientSound actors: {} null sounds, {} overlapping duplicates.", AmbientActors.Num(), NullSoundActors.Num(), DuplicatePairs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
