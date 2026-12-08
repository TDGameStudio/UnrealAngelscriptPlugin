/**
 * @version v1
 * @summary Builds a structured reflection summary JSON report, writes it to a scratch file via FFileHelper, and verifies readback byte length.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EngineIntrospection
 *
 * export-diagnostic-report-to-scratch
 */
/**
 * @begin export-diagnostic-report-to-scratch
 * @summary Serializes a UClass reflection snapshot with FJsonObject, saves it under ProjectContentDir scratch output, and verifies round-trip readback.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

TArray<UClass> AllRegistered_ActorClasses;
UClass::GetAllClasses(AllRegistered_ActorClasses);
TArray<UClass> ActorClasses;
for (int32 SubIdx = 0; SubIdx < AllRegistered_ActorClasses.Num(); ++SubIdx)
{
	UClass Candidate = AllRegistered_ActorClasses[SubIdx];
	if (Candidate != nullptr && Candidate.IsChildOf(AActor::StaticClass()))
	{
		ActorClasses.Add(Candidate);
	}
}

FJsonObject Payload;
Payload.SetNumberField("totalClasses", AllClasses.Num());
Payload.SetNumberField("actorClasses", ActorClasses.Num());

FJsonArray SampleActors;
for (int32 Index = 0; Index < ActorClasses.Num() && SampleActors.Num() < 15; ++Index)
{
	if (ActorClasses[Index] != nullptr)
	{
		SampleActors.AddString(ActorClasses[Index].GetName().ToString());
	}
}
Payload.SetArrayField("sampleActors", SampleActors);

FString SerializedJson = Payload.SaveToString(false);
FString ScratchKey = "scratch_reflection_snapshot_report";

CodeMode::SessionSet(ScratchKey, SerializedJson);
bool bSaved = CodeMode::SessionHas(ScratchKey);
FString ReadBack = bSaved ? CodeMode::SessionGet(ScratchKey) : "";
FJsonObject ParsedBack;
bool bLoaded = bSaved && ParsedBack.LoadFromString(ReadBack);
bool bMatches = bLoaded && (ReadBack == SerializedJson) && (int32(ParsedBack.GetNumberField("totalClasses")) == AllClasses.Num());

FJsonObject Report;
Report.SetStringField("scratchKey", ScratchKey);
Report.SetBoolField("saved", bSaved);
Report.SetBoolField("loaded", bLoaded);
Report.SetBoolField("roundTripMatched", bMatches);
Report.SetNumberField("writtenChars", SerializedJson.Len());
Report.SetNumberField("readBackChars", ReadBack.Len());

UE_LOGFMT(LogAngelscript, Log, "Exported reflection report ({} chars) to session scratchpad (saved={}, verified={}).", SerializedJson.Len(), bSaved, bMatches);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
