/**
 * @version v1
 * @summary Detects visual-to-simulation coordinate desync between Mass FTransformFragment data and spawned Actor representations.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassCrowd
 *
 * detect-mass-visual-desync-from-simulation
 */
/**
 * @begin detect-mass-visual-desync-from-simulation
 * @summary Compares FTransformFragment locations against linked AActor world transforms to catch stalled translation sync processors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Mass visual desync audit.");
}

UMassEntitySubsystem MassSubsystem = MassDebug::GetEntitySubsystem(World);
if (MassSubsystem == nullptr)
{
	Throw("UMassEntitySubsystem is not available in the current world.");
}

TArray<FMassActorSyncSample> Samples;
MassCrowdDebug::SampleActorTransformSync(MassSubsystem, Samples);

const float32 MaxAllowedDriftCm = 75.0f;
float32 PeakDriftCm = 0.0f;
FJsonArray DesyncedEntities;

for (int32 Index = 0; Index < Samples.Num(); ++Index)
{
	FMassActorSyncSample Sample = Samples[Index];
	float32 DriftCm = Sample.SimLocation.Distance(Sample.ActorLocation);
	if (DriftCm > PeakDriftCm)
	{
		PeakDriftCm = DriftCm;
	}

	if (DriftCm > MaxAllowedDriftCm)
	{
		FJsonObject Item;
		Item.SetStringField("entityHandle", Sample.EntityHandleLabel);
		Item.SetStringField("actorName", Sample.ActorName);
		Item.SetNumberField("driftCm", DriftCm);
		Item.SetStringField("lodTier", Sample.LODTierName);
		DesyncedEntities.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Mass entity {} drifted {} cm from actor {}.", Sample.EntityHandleLabel, DriftCm, Sample.ActorName);
	}
}

FJsonObject Report;
Report.SetNumberField("sampledActorEntities", Samples.Num());
Report.SetNumberField("desyncedCount", DesyncedEntities.Num());
Report.SetNumberField("peakDriftCm", PeakDriftCm);
Report.SetArrayField("desyncedEntities", DesyncedEntities);

UE_LOGFMT(LogAngelscript, Log, "Mass visual sync audit: {}/{} entities drifted > {} cm (peak={} cm).", DesyncedEntities.Num(), Samples.Num(), MaxAllowedDriftCm, PeakDriftCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
