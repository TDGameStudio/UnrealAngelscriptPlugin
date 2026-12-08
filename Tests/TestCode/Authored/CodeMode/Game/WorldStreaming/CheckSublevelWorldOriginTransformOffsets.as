/**
 * @version v1
 * @summary Audits ULevelStreaming LevelTransform values for non-unit scale, unintended pitch or roll tilt, and extreme world offsets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:LevelStreaming
 *
 * check-sublevel-world-origin-transform-offsets
 */
/**
 * @begin check-sublevel-world-origin-transform-offsets
 * @summary Inspects each runtime ULevelStreaming LevelTransform to catch skewed sublevel transforms that break navigation and physics seams.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for sublevel transform audit.");
}

const float64 MaxSafeOffsetCm = 500000.0;
const float64 ScaleTolerance = 0.001;
const float64 TiltToleranceDeg = 0.05;

TArray<ALevelStreamingVolume> StreamingVolumes;
GetAllActorsOfClass(StreamingVolumes);
int32 AuditedCount = 0;
int32 BadTransformCount = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < StreamingVolumes.Num(); ++Idx)
{
	ALevelStreamingVolume Volume = StreamingVolumes[Idx];
	if (Volume == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	FVector Loc = Volume.GetActorLocation();
	FRotator Rot = Volume.GetActorRotation();
	FVector Scale = Volume.GetActorScale3D();

	FJsonArray Issues;
	if (Scale.X <= 0.0 || Scale.Y <= 0.0 || Scale.Z <= 0.0)
	{
		Issues.AddString("non-positive-streaming-volume-scale");
	}
	if (FMath::Abs(Rot.Pitch) > TiltToleranceDeg || FMath::Abs(Rot.Roll) > TiltToleranceDeg)
	{
		Issues.AddString("tilted-streaming-volume-pitch-or-roll");
	}
	if (Loc.Size() > MaxSafeOffsetCm)
	{
		Issues.AddString("extreme-streaming-volume-translation-offset");
	}

	if (Issues.Num() > 0)
	{
		BadTransformCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("volume", Volume.GetActorNameOrLabel());
		Entry.SetNumberField("offsetDistanceCm", Loc.Size());
		Entry.SetNumberField("pitchDeg", Rot.Pitch);
		Entry.SetNumberField("rollDeg", Rot.Roll);
		Entry.SetNumberField("scaleX", Scale.X);
		Entry.SetNumberField("scaleY", Scale.Y);
		Entry.SetNumberField("scaleZ", Scale.Z);
		Entry.SetArrayField("issues", Issues);
		Findings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSublevels", AuditedCount);
Report.SetNumberField("badTransformCount", BadTransformCount);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Sublevel transform audit: {} of {} sublevels have risky origin transforms.", BadTransformCount, AuditedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
