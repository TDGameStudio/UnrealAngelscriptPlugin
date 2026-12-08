/**
 * @version v1
 * @summary Audits Mass LOD significance hysteresis margins to catch entities rapidly oscillating between adjacent LOD tiers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassCrowd
 *
 * check-mass-lod-significance-hysteresis
 */
/**
 * @begin check-mass-lod-significance-hysteresis
 * @summary Inspects Mass LOD collector transition counts and flags entities bouncing between tiers within a short window.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Mass LOD hysteresis audit.");
}

UMassLODSubsystem LODSubsystem = MassCrowdDebug::GetLODSubsystem(World);
if (LODSubsystem == nullptr)
{
	Throw("UMassLODSubsystem is not initialized in this world.");
}

TArray<FMassLODHysteresisRecord> Records;
MassCrowdDebug::GetLODHysteresisRecords(LODSubsystem, Records);

const int32 MaxTierFlipsPerFiveSec = 4;
int32 TotalFlipsObserved = 0;
FJsonArray OscillatingEntities;

for (int32 Index = 0; Index < Records.Num(); ++Index)
{
	FMassLODHysteresisRecord Rec = Records[Index];
	TotalFlipsObserved += Rec.TierFlipCountLastFiveSec;

	if (Rec.TierFlipCountLastFiveSec > MaxTierFlipsPerFiveSec)
	{
		FJsonObject Item;
		Item.SetStringField("entityHandle", Rec.EntityHandleLabel);
		Item.SetStringField("currentLOD", Rec.CurrentLODName);
		Item.SetNumberField("tierFlipsLastFiveSec", Rec.TierFlipCountLastFiveSec);
		Item.SetNumberField("distanceToViewerCm", Rec.DistanceToNearestViewerCm);
		Item.SetNumberField("configuredBufferHysteresis", Rec.ConfiguredBufferHysteresis);
		OscillatingEntities.AddObject(Item);
		UE_LOGFMT(LogAngelscript, Warning, "Mass entity {} flipped LOD {} times in 5s.", Rec.EntityHandleLabel, Rec.TierFlipCountLastFiveSec);
	}
}

FJsonObject Report;
Report.SetNumberField("trackedEntities", Records.Num());
Report.SetNumberField("totalFlipsObserved", TotalFlipsObserved);
Report.SetNumberField("oscillatingCount", OscillatingEntities.Num());
Report.SetArrayField("oscillatingEntities", OscillatingEntities);

UE_LOGFMT(LogAngelscript, Log, "Mass LOD hysteresis audit: {} oscillating entities across {} tracked.", OscillatingEntities.Num(), Records.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
