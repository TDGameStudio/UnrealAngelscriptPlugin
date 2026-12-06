/**
 * @version v1
 * @summary Audits ULevelStreaming LevelTransform values for non-unit scale, unintended pitch or roll tilt, and extreme world offsets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:LevelStreaming
 *
 * audit-sublevel-world-origin-transform-offsets
 */
/**
 * @begin audit-sublevel-world-origin-transform-offsets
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

TArray<ULevelStreaming> StreamingLevels = World.GetStreamingLevels();
int32 AuditedCount = 0;
int32 BadTransformCount = 0;
FJsonArray Findings;

for (int32 Idx = 0; Idx < StreamingLevels.Num(); ++Idx)
{
	ULevelStreaming Sublevel = StreamingLevels[Idx];
	if (Sublevel == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	FTransform Xform = Sublevel.LevelTransform;
	FVector Loc = Xform.GetLocation();
	FRotator Rot = Xform.Rotator();
	FVector Scale = Xform.GetScale3D();

	FJsonArray Issues;
	if (Math::Abs(Scale.X - 1.0) > ScaleTolerance || Math::Abs(Scale.Y - 1.0) > ScaleTolerance || Math::Abs(Scale.Z - 1.0) > ScaleTolerance)
	{
		Issues.AddString("non-unit-sublevel-scale");
	}
	if (Math::Abs(Rot.Pitch) > TiltToleranceDeg || Math::Abs(Rot.Roll) > TiltToleranceDeg)
	{
		Issues.AddString("tilted-sublevel-pitch-or-roll");
	}
	if (Loc.Size() > MaxSafeOffsetCm)
	{
		Issues.AddString("extreme-sublevel-translation-offset");
	}

	if (Issues.Num() > 0)
	{
		BadTransformCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("packageName", f"{Sublevel.GetWorldAssetPackageFName()}");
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

Log(f"Sublevel transform audit: {BadTransformCount} of {AuditedCount} sublevels have risky origin transforms.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
