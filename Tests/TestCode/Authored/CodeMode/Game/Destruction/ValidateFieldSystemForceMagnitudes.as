/**
 * @version v1
 * @summary Validates queued Chaos FieldSystem strain and force magnitudes to detect NaN, infinite, or runaway impulse values before solver instability.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosFieldSystem
 *
 * validate-field-system-strain-and-force-magnitudes
 */
/**
 * @begin validate-field-system-strain-and-force-magnitudes
 * @summary Evaluates pending Chaos field node outputs across active UFieldSystemComponent instances for non-finite or extreme impulse magnitudes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for FieldSystem strain and force magnitude validation.");
}

float32 MaxSafeForceMagnitude = 50000000.0f;
TArray<FChaosFieldMagnitudeSample> Samples;
ChaosFieldDebug::SampleActiveFieldMagnitudes(World, Samples);

int32 NonFiniteCount = 0;
int32 ExtremeMagnitudeCount = 0;
FJsonArray InvalidSamples;

for (int32 Idx = 0; Idx < Samples.Num(); ++Idx)
{
	FChaosFieldMagnitudeSample Sample = Samples[Idx];
	bool bExtreme = Sample.PeakMagnitude > MaxSafeForceMagnitude;
	if (Sample.bHasNonFiniteValues)
	{
		NonFiniteCount++;
	}
	if (bExtreme)
	{
		ExtremeMagnitudeCount++;
	}

	if (Sample.bHasNonFiniteValues || bExtreme)
	{
		FJsonObject Item;
		Item.SetStringField("ownerActor", Sample.OwnerActorLabel);
		Item.SetStringField("fieldType", Sample.FieldNodeClassName);
		Item.SetNumberField("peakMagnitude", Sample.PeakMagnitude);
		Item.SetBoolField("hasNonFinite", Sample.bHasNonFiniteValues);
		InvalidSamples.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("sampledFields", Samples.Num());
Report.SetNumberField("nonFiniteCount", NonFiniteCount);
Report.SetNumberField("extremeMagnitudeCount", ExtremeMagnitudeCount);
Report.SetArrayField("invalidSamples", InvalidSamples);

if (InvalidSamples.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} FieldSystem commands with non-finite or extreme force magnitudes.", InvalidSamples.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Validated {} active Chaos FieldSystem force and strain magnitudes within safe bounds.", Samples.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
