/**
 * @version v1
 * @summary Builds a structured reflection summary JSON report, writes it to a scratch file via FFileHelper, and verifies readback byte length.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:EngineIntrospection
 *
 * export-structured-diagnostic-report-to-scratch-file
 */
/**
 * @begin export-structured-diagnostic-report-to-scratch-file
 * @summary Serializes a UClass reflection snapshot with FJsonObject, saves it under ProjectContentDir scratch output, and verifies round-trip readback.
 * @topic CodeMode
 */
TArray<UClass> AllClasses;
UClass::GetAllClasses(AllClasses);

TArray<UClass> ActorClasses;
UClass::GetAllSubclassesOf(AActor::StaticClass(), ActorClasses);

FJsonObject Payload;
Payload.SetNumberField("totalClasses", AllClasses.Num());
Payload.SetNumberField("actorClasses", ActorClasses.Num());

FJsonArray SampleActors;
for (int32 Index = 0; Index < ActorClasses.Num() && SampleActors.Num() < 15; ++Index)
{
	if (ActorClasses[Index] != nullptr)
	{
		SampleActors.AddString(ActorClasses[Index].GetName());
	}
}
Payload.SetArrayField("sampleActors", SampleActors);

FString SerializedJson = Payload.SaveToString(false);
FString OutputPath = FPaths::ProjectContentDir() + "../Saved/AgentTemp/codemode-corpus/ReflectionSnapshotReport.json";

bool bSaved = FFileHelper::SaveStringToFile(SerializedJson, OutputPath);
FString ReadBack;
bool bLoaded = bSaved && FFileHelper::LoadFileToString(ReadBack, OutputPath);
bool bMatches = bLoaded && (ReadBack == SerializedJson);

FJsonObject Report;
Report.SetStringField("outputPath", OutputPath);
Report.SetBoolField("saved", bSaved);
Report.SetBoolField("loaded", bLoaded);
Report.SetBoolField("roundTripMatched", bMatches);
Report.SetNumberField("writtenChars", SerializedJson.Len());
Report.SetNumberField("readBackChars", ReadBack.Len());

Log(f"Exported reflection report ({SerializedJson.Len()} chars) to scratch file (saved={bSaved}, verified={bMatches}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
