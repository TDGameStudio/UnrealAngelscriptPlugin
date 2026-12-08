/**
 * @version v1
 * @summary Checkpoints an initial UClass discovery sweep into the Code Mode SessionId scratchpad as pure JSON for multi-turn pipelines.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SessionScratchpad
 *
 * checkpoint-discovery-in-session
 */
/**
 * @begin checkpoint-discovery-in-session
 * @summary Scans UActorComponent subclasses, serializes a bounded JSON checkpoint, and stores stage metadata via CodeMode::SessionSet.
 * @topic CodeMode
 */
TArray<UClass> AllRegistered_ComponentClasses;
UClass::GetAllClasses(AllRegistered_ComponentClasses);
TArray<UClass> ComponentClasses;
for (int32 SubIdx = 0; SubIdx < AllRegistered_ComponentClasses.Num(); ++SubIdx)
{
	UClass Candidate = AllRegistered_ComponentClasses[SubIdx];
	if (Candidate != nullptr && Candidate.IsChildOf(UActorComponent::StaticClass()))
	{
		ComponentClasses.Add(Candidate);
	}
}

FJsonArray CandidateNames;
int32 SampleLimit = 40;
for (int32 Index = 0; Index < ComponentClasses.Num() && CandidateNames.Num() < SampleLimit; ++Index)
{
	UClass Cls = ComponentClasses[Index];
	if (Cls != nullptr && !Cls.GetName().ToString().StartsWith("SKEL_"))
	{
		CandidateNames.AddString(Cls.GetName().ToString());
	}
}

FJsonObject Checkpoint;
Checkpoint.SetStringField("stage", "discovery");
Checkpoint.SetNumberField("totalDiscovered", ComponentClasses.Num());
Checkpoint.SetNumberField("cursorOffset", CandidateNames.Num());
Checkpoint.SetArrayField("sampleCandidates", CandidateNames);

FString CheckpointPayload = Checkpoint.SaveToString(false);
CodeMode::SessionSet("pipeline_stage", "discovery");
CodeMode::SessionSet("pipeline_cursor", FString::Format("{}", CandidateNames.Num()));
CodeMode::SessionSet("pipeline_checkpoint", CheckpointPayload);

bool bAllStored = CodeMode::SessionHas("pipeline_stage")
	&& CodeMode::SessionHas("pipeline_cursor")
	&& CodeMode::SessionHas("pipeline_checkpoint");

FJsonObject Report;
Report.SetBoolField("checkpointSaved", bAllStored);
Report.SetNumberField("totalDiscovered", ComponentClasses.Num());
Report.SetNumberField("savedSamples", CandidateNames.Num());
Report.SetNumberField("payloadBytes", CheckpointPayload.Len());

UE_LOGFMT(LogAngelscript, Log, "Saved discovery checkpoint ({} samples, {} chars) to session scratchpad.", CandidateNames.Num(), CheckpointPayload.Len());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
