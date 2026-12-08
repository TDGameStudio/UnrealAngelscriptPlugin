/**
 * @version v1
 * @summary Measures pivot-to-bounds offset distances on ALevelInstance and APackedLevelActor placements to catch far-off pivots that break snapping and culling.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-li-pivot-offset-and-bounds-inflation
 */
/**
 * @begin check-li-pivot-offset-and-bounds-inflation
 * @summary Compares each ALevelInstance actor origin against its aggregate actor bounds center and flags offsets greater than 1000 cm.
 * @topic CodeMode
 */
const float64 MaxSafePivotOffsetCm = 1000.0;
const float64 MaxReasonableRadiusCm = 15000.0;

TArray<ALevelInstance> LevelInstances;
GetAllActorsOfClass(LevelInstances);

int32 OffsetOutlierCount = 0;
int32 InflatedBoundsCount = 0;
FJsonArray Outliers;

for (int32 Index = 0; Index < LevelInstances.Num(); ++Index)
{
	ALevelInstance Instance = LevelInstances[Index];
	if (Instance == nullptr)
	{
		continue;
	}

	FVector BoundsOrigin;
	FVector BoundsExtent;
	Instance.GetActorBounds(false, BoundsOrigin, BoundsExtent, true);
	float64 BoundsRadius = BoundsExtent.Size();
	if (BoundsRadius < 1.0)
	{
		continue;
	}

	FVector PivotPos = Instance.GetActorLocation();
	float64 PivotOffsetCm = PivotPos.Distance(BoundsOrigin);
	bool bFarPivot = PivotOffsetCm > MaxSafePivotOffsetCm;
	bool bHugeBounds = BoundsRadius > MaxReasonableRadiusCm;

	if (bFarPivot || bHugeBounds)
	{
		if (bFarPivot)
		{
			OffsetOutlierCount += 1;
		}
		if (bHugeBounds)
		{
			InflatedBoundsCount += 1;
		}

		FJsonObject Entry;
		Entry.SetStringField("actor", Instance.GetActorNameOrLabel());
		Entry.SetBoolField("isPackedLevelActor", Cast<APackedLevelActor>(Instance) != nullptr);
		Entry.SetNumberField("pivotOffsetCm", PivotOffsetCm);
		Entry.SetNumberField("boundsRadiusCm", BoundsRadius);
		Entry.SetBoolField("farPivotOutlier", bFarPivot);
		Entry.SetBoolField("inflatedBounds", bHugeBounds);
		Outliers.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("levelInstanceCount", LevelInstances.Num());
Report.SetNumberField("maxSafePivotOffsetCm", MaxSafePivotOffsetCm);
Report.SetNumberField("farPivotOutlierCount", OffsetOutlierCount);
Report.SetNumberField("inflatedBoundsCount", InflatedBoundsCount);
Report.SetArrayField("outliers", Outliers);

if (Outliers.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Flagged {} LevelInstances with far-off pivots and {} with inflated bounds.", OffsetOutlierCount, InflatedBoundsCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified centered pivots and healthy bounds across {} LevelInstances.", LevelInstances.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
