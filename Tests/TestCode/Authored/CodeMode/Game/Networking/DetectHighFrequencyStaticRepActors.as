/**
 * @version v1
 * @summary Detect replicated actors with high net update frequency despite having static or non-ticking root components.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-high-frequency-static-rep-actors
 */
/**
 * @begin detect-high-frequency-static-rep-actors
 * @summary Scan replicated actors whose net update frequency is 60 Hz or higher while their root component is static or actor ticking is disabled.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld found for net update frequency audit.");
}

const float32 HighFrequencyThreshold = 60.0f;
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ReplicatedCount = 0;
TMap<FString, int32> OffendersByClass;
FJsonArray Offenders;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetRemoteRole() == ENetRole::ROLE_None)
	{
		continue;
	}

	ReplicatedCount += 1;
	float32 UpdateFreq = Actor.GetNetUpdateFrequency();
	if (UpdateFreq < HighFrequencyThreshold)
	{
		continue;
	}

	USceneComponent RootComp = Actor.GetRootComponent();
	bool bRootIsStatic = (RootComp != nullptr && RootComp.Mobility == EComponentMobility::Static);
	bool bTickEnabled = Actor.IsActorTickEnabled();

	if (bRootIsStatic || !bTickEnabled)
	{
		FString ClassName = Actor.GetClass().GetName().ToString();
		int32 PrevCount = 0;
		if (OffendersByClass.Find(ClassName, PrevCount))
		{
			OffendersByClass[ClassName] = PrevCount + 1;
		}
		else
		{
			OffendersByClass.Add(ClassName, 1);
		}

		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetStringField("class", ClassName);
		Entry.SetNumberField("netUpdateFrequency", UpdateFreq);
		Entry.SetBoolField("rootIsStatic", bRootIsStatic);
		Entry.SetBoolField("tickEnabled", bTickEnabled);
		Offenders.AddObject(Entry);
	}
}

FJsonObject ClassSummary;
TArray<FString> ClassKeys;
OffendersByClass.GetKeys(ClassKeys);
for (int32 KeyIdx = 0; KeyIdx < ClassKeys.Num(); ++KeyIdx)
{
	FString ClassName = ClassKeys[KeyIdx];
	ClassSummary.SetNumberField(ClassName, OffendersByClass[ClassName]);
}

FJsonObject Report;
Report.SetNumberField("replicatedActors", ReplicatedCount);
Report.SetNumberField("thresholdHz", HighFrequencyThreshold);
Report.SetNumberField("offenderCount", Offenders.Num());
Report.SetObjectField("offendersByClass", ClassSummary);
Report.SetArrayField("offenders", Offenders);

if (Offenders.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} static or non-ticking replicated actors polling at >= {} Hz.", Offenders.Num(), HighFrequencyThreshold);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} replicated actors passed high-frequency static check.", ReplicatedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
