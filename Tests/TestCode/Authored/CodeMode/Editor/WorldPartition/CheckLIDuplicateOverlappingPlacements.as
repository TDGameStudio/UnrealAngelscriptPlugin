/**
 * @version v1
 * @summary Detects accidental duplicate overlapping ALevelInstance and APackedLevelActor placements at nearly identical world transforms.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-li-duplicate-overlapping-placements
 */
/**
 * @begin check-li-duplicate-overlapping-placements
 * @summary Performs pairwise transform comparison across same-class ALevelInstance actors to catch accidental Ctrl+D stacked assemblies.
 * @topic CodeMode
 */
const float64 DuplicateDistanceThresholdCm = 5.0;
const float64 DuplicateAngleThresholdDeg = 1.0;

TArray<ALevelInstance> LevelInstances;
GetAllActorsOfClass(LevelInstances);

TArray<FString> CachedClasses;
TArray<FVector> CachedLocations;
TArray<FRotator> CachedRotations;
TArray<FString> CachedLabels;

for (int32 Index = 0; Index < LevelInstances.Num(); ++Index)
{
	ALevelInstance Instance = LevelInstances[Index];
	if (Instance == nullptr)
	{
		continue;
	}

	CachedClasses.Add(Instance.GetClass().GetPathName());
	CachedLocations.Add(Instance.GetActorLocation());
	CachedRotations.Add(Instance.GetActorRotation());
	CachedLabels.Add(Instance.GetActorNameOrLabel());
}

int32 DuplicatePairCount = 0;
FJsonArray DuplicatePairs;

for (int32 FirstIdx = 0; FirstIdx < CachedLabels.Num(); ++FirstIdx)
{
	for (int32 SecondIdx = FirstIdx + 1; SecondIdx < CachedLabels.Num(); ++SecondIdx)
	{
		if (CachedClasses[FirstIdx] != CachedClasses[SecondIdx])
		{
			continue;
		}

		float64 DistCm = CachedLocations[FirstIdx].Distance(CachedLocations[SecondIdx]);
		if (DistCm > DuplicateDistanceThresholdCm)
		{
			continue;
		}

		FRotator DeltaRot = (CachedRotations[FirstIdx] - CachedRotations[SecondIdx]).GetNormalized();
		float64 MaxAngleDelta = FMath::Max(FMath::Abs(DeltaRot.Pitch), FMath::Max(FMath::Abs(DeltaRot.Yaw), FMath::Abs(DeltaRot.Roll)));
		if (MaxAngleDelta <= DuplicateAngleThresholdDeg)
		{
			DuplicatePairCount += 1;
			UE_LOGFMT(LogAngelscript, Warning, "Duplicate overlapping LevelInstance pair: {} and {} ({} cm apart).", CachedLabels[FirstIdx], CachedLabels[SecondIdx], DistCm);

			FJsonObject Entry;
			Entry.SetStringField("actorA", CachedLabels[FirstIdx]);
			Entry.SetStringField("actorB", CachedLabels[SecondIdx]);
			Entry.SetStringField("classPath", CachedClasses[FirstIdx]);
			Entry.SetNumberField("distanceCm", DistCm);
			Entry.SetNumberField("maxRotationDeltaDeg", MaxAngleDelta);
			DuplicatePairs.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("levelInstanceCount", CachedLabels.Num());
Report.SetNumberField("duplicatePairCount", DuplicatePairCount);
Report.SetArrayField("duplicatePairs", DuplicatePairs);

if (DuplicatePairCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} duplicate overlapping LevelInstance or PackedLevelActor pairs.", DuplicatePairCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} LevelInstances with zero overlapping duplicate placements.", CachedLabels.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
