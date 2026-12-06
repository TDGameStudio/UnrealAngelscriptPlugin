/**
 * @version v1
 * @summary Checkpoints an initial UClass discovery sweep into the Code Mode SessionId scratchpad as pure JSON for multi-turn pipelines.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:SessionScratchpad
 *
 * checkpoint-discovery-stage-in-session-scratchpad
 */
/**
 * @begin checkpoint-discovery-stage-in-session-scratchpad
 * @summary Scans UActorComponent subclasses, serializes a bounded JSON checkpoint, and stores stage metadata via CodeMode::SessionSet.
 * @topic CodeMode
 */
TArray<UClass> ComponentClasses;
UClass::GetAllSubclassesOf(UActorComponent::StaticClass(), ComponentClasses);

FJsonArray CandidateNames;
int32 SampleLimit = 40;
for (int32 Index = 0; Index < ComponentClasses.Num() && CandidateNames.Num() < SampleLimit; ++Index)
{
	UClass Cls = ComponentClasses[Index];
	if (Cls != nullptr && !Cls.GetName().StartsWith("SKEL_"))
	{
		CandidateNames.AddString(Cls.GetName());
	}
}

FJsonObject Checkpoint;
Checkpoint.SetStringField("stage", "discovery");
Checkpoint.SetNumberField("totalDiscovered", ComponentClasses.Num());
Checkpoint.SetNumberField("cursorOffset", CandidateNames.Num());
Checkpoint.SetArrayField("sampleCandidates", CandidateNames);

FString CheckpointPayload = Checkpoint.SaveToString(false);
CodeMode::SessionSet("pipeline_stage", "discovery");
CodeMode::SessionSet("pipeline_cursor", f"{CandidateNames.Num()}");
CodeMode::SessionSet("pipeline_checkpoint", CheckpointPayload);

bool bAllStored = CodeMode::SessionHas("pipeline_stage")
	&& CodeMode::SessionHas("pipeline_cursor")
	&& CodeMode::SessionHas("pipeline_checkpoint");

FJsonObject Report;
Report.SetBoolField("checkpointSaved", bAllStored);
Report.SetNumberField("totalDiscovered", ComponentClasses.Num());
Report.SetNumberField("savedSamples", CandidateNames.Num());
Report.SetNumberField("payloadBytes", CheckpointPayload.Len());

Log(f"Saved discovery checkpoint ({CandidateNames.Num()} samples, {CheckpointPayload.Len()} chars) to session scratchpad.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
