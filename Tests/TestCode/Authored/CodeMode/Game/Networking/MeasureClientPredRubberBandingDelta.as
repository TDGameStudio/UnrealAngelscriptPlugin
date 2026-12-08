/**
 * @version v1
 * @summary Measure ClientAdjustPosition positional and velocity rubber-banding deltas to separate minor nudges from severe teleports.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * measure-client-pred-rubber-banding-delta
 */
/**
 * @begin measure-client-pred-rubber-banding-delta
 * @summary Bucket recent client prediction correction events into minor smoothing nudges, moderate snaps, and severe teleports.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for rubber-banding delta measurement.");
}

TArray<FPredictionCorrectionSample> Samples = NetDebug::GetRecentMovementCorrectionSamples(World);

int32 MinorNudgeCount = 0;
int32 ModerateSnapCount = 0;
int32 SevereTeleportCount = 0;
float32 MaxLocationDeltaCm = 0.0f;
float32 MaxVelocityDeltaCmPerSec = 0.0f;
FJsonArray SevereTeleports;

for (int32 SIdx = 0; SIdx < Samples.Num(); ++SIdx)
{
	FPredictionCorrectionSample Sample = Samples[SIdx];
	float32 LocDelta = Sample.LocationErrorCm;
	float32 VelDelta = Sample.VelocityErrorCmPerSec;

	if (LocDelta > MaxLocationDeltaCm)
	{
		MaxLocationDeltaCm = LocDelta;
	}
	if (VelDelta > MaxVelocityDeltaCmPerSec)
	{
		MaxVelocityDeltaCmPerSec = VelDelta;
	}

	if (LocDelta >= 150.0f)
	{
		SevereTeleportCount += 1;
		FJsonObject Ev;
		Ev.SetStringField("character", Sample.CharacterName);
		Ev.SetNumberField("locationDeltaCm", LocDelta);
		Ev.SetNumberField("velocityDeltaCmPerSec", VelDelta);
		Ev.SetStringField("movementMode", Sample.MovementModeName);
		Ev.SetNumberField("clientRttMs", Sample.ClientRttMs);
		SevereTeleports.AddObject(Ev);
	}
	else if (LocDelta >= 25.0f)
	{
		ModerateSnapCount += 1;
	}
	else
	{
		MinorNudgeCount += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalSamples", Samples.Num());
Report.SetNumberField("minorNudgesUnder25Cm", MinorNudgeCount);
Report.SetNumberField("moderateSnaps25To150Cm", ModerateSnapCount);
Report.SetNumberField("severeTeleportsOver150Cm", SevereTeleportCount);
Report.SetNumberField("maxLocationDeltaCm", MaxLocationDeltaCm);
Report.SetNumberField("maxVelocityDeltaCmPerSec", MaxVelocityDeltaCmPerSec);
Report.SetArrayField("severeTeleportEvents", SevereTeleports);

UE_LOGFMT(LogAngelscript, Log, "Rubber-banding deltas: {} corrections (minor={}, moderate={}, severe={}, max={} cm).", Samples.Num(), MinorNudgeCount, ModerateSnapCount, SevereTeleportCount, MaxLocationDeltaCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
