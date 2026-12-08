/**
 * @version v1
 * @summary Performs pairwise AABB intersection checks across trigger volumes tagged as mutually exclusive safe and hazard zones.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-overlapping-mut-excl-trigger-zones
 */
/**
 * @begin detect-overlapping-mut-excl-trigger-zones
 * @summary Compares bounding boxes of Zone:Safe and Zone:Hazard ATriggerVolume actors to detect contradictory overlapping gameplay regions.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for mutually exclusive trigger zone audit.");
}

TArray<ATriggerVolume> SafeZones;
GetAllActorsOfClassWithTag(FName("Zone:Safe"), SafeZones);

TArray<ATriggerVolume> HazardZones;
GetAllActorsOfClassWithTag(FName("Zone:Hazard"), HazardZones);

int32 ConflictCount = 0;
FJsonArray Conflicts;

for (int32 SafeIdx = 0; SafeIdx < SafeZones.Num(); ++SafeIdx)
{
	ATriggerVolume SafeVol = SafeZones[SafeIdx];
	if (SafeVol == nullptr)
	{
		continue;
	}

	FVector SafeOrigin;
	FVector SafeExtent;
	SafeVol.GetActorBounds(false, SafeOrigin, SafeExtent);

	for (int32 HazIdx = 0; HazIdx < HazardZones.Num(); ++HazIdx)
	{
		ATriggerVolume HazVol = HazardZones[HazIdx];
		if (HazVol == nullptr)
		{
			continue;
		}

		FVector HazOrigin;
		FVector HazExtent;
		HazVol.GetActorBounds(false, HazOrigin, HazExtent);

		bool bOverlapX = FMath::Abs(SafeOrigin.X - HazOrigin.X) < (SafeExtent.X + HazExtent.X);
		bool bOverlapY = FMath::Abs(SafeOrigin.Y - HazOrigin.Y) < (SafeExtent.Y + HazExtent.Y);
		bool bOverlapZ = FMath::Abs(SafeOrigin.Z - HazOrigin.Z) < (SafeExtent.Z + HazExtent.Z);

		if (bOverlapX && bOverlapY && bOverlapZ)
		{
			ConflictCount += 1;
			FJsonObject Pair;
			Pair.SetStringField("safeZone", SafeVol.GetActorNameOrLabel());
			Pair.SetStringField("hazardZone", HazVol.GetActorNameOrLabel());
			Pair.SetNumberField("centerDistanceCm", (SafeOrigin - HazOrigin).Size());
			Conflicts.AddObject(Pair);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("safeZoneCount", SafeZones.Num());
Report.SetNumberField("hazardZoneCount", HazardZones.Num());
Report.SetNumberField("conflictCount", ConflictCount);
Report.SetArrayField("conflicts", Conflicts);

UE_LOGFMT(LogAngelscript, Log, "Mutually exclusive trigger zone audit: {} safe/hazard overlap conflicts across {} safe and {} hazard volumes.", ConflictCount, SafeZones.Num(), HazardZones.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
