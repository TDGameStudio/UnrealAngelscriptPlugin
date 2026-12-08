/**
 * @version v1
 * @summary Audits PhysicsVolume and PainCausingVolume actors for fluid friction, water volume flags, and damage tick settings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * check-physics-and-pain-causing-volumes
 */
/**
 * @begin check-physics-and-pain-causing-volumes
 * @summary Inspects all PhysicsVolume and PainCausingVolume actors via FPropertyBridge for misconfigured damage intervals or water flags.
 * @topic CodeMode
 */
TArray<APhysicsVolume> PhysicsVolumes;
GetAllActorsOfClass(PhysicsVolumes);

int32 WaterVolumeCount = 0;
int32 PainVolumeCount = 0;
int32 MisconfiguredPainCount = 0;
FJsonArray VolumeEntries;

for (int32 Index = 0; Index < PhysicsVolumes.Num(); ++Index)
{
	APhysicsVolume Vol = PhysicsVolumes[Index];
	if (Vol == nullptr)
	{
		continue;
	}

	FString WaterFlag = CodeMode::Reflection::GetPropertyText(Vol, "bWaterVolume");
	FString FluidFriction = CodeMode::Reflection::GetPropertyText(Vol, "FluidFriction");
	FString TerminalVelocity = CodeMode::Reflection::GetPropertyText(Vol, "TerminalVelocity");

	if (WaterFlag == "True")
	{
		WaterVolumeCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("actor", Vol.GetActorNameOrLabel());
	Entry.SetStringField("waterVolume", WaterFlag);
	Entry.SetStringField("fluidFriction", FluidFriction);
	Entry.SetStringField("terminalVelocity", TerminalVelocity);

	APainCausingVolume PainVol = Cast<APainCausingVolume>(Vol);
	if (PainVol != nullptr)
	{
		PainVolumeCount += 1;
		FString PainEnabled = CodeMode::Reflection::GetPropertyText(PainVol, "bPainCausing");
		FString DamagePerSec = CodeMode::Reflection::GetPropertyText(PainVol, "DamagePerSec");
		FString PainInterval = CodeMode::Reflection::GetPropertyText(PainVol, "PainInterval");

		bool bBadPain = PainEnabled == "True" && (DamagePerSec == "0.000000" || PainInterval == "0.000000");
		if (bBadPain)
		{
			MisconfiguredPainCount += 1;
		}

		Entry.SetBoolField("isPainCausingVolume", true);
		Entry.SetStringField("painEnabled", PainEnabled);
		Entry.SetStringField("damagePerSec", DamagePerSec);
		Entry.SetStringField("painInterval", PainInterval);
		Entry.SetBoolField("misconfiguredPain", bBadPain);
	}

	VolumeEntries.AddObject(Entry);
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} PhysicsVolumes (water={}, pain={}, misconfiguredPain={}).", PhysicsVolumes.Num(), WaterVolumeCount, PainVolumeCount, MisconfiguredPainCount);

FJsonObject Report;
Report.SetNumberField("totalPhysicsVolumes", PhysicsVolumes.Num());
Report.SetNumberField("waterVolumeCount", WaterVolumeCount);
Report.SetNumberField("painVolumeCount", PainVolumeCount);
Report.SetNumberField("misconfiguredPainCount", MisconfiguredPainCount);
Report.SetArrayField("volumes", VolumeEntries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
