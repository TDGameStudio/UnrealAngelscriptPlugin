/**
 * @version v1
 * @summary Build a structured runtime QA pass/fail report, write it to disk via FFileHelper::SaveStringToFile, read it back, and verify byte-exact integrity.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:TelemetryProbe
 *
 * verify-json-report-export-and-readback
 */
/**
 * @begin verify-json-report-export-and-readback
 * @summary Constructs a QA assertion summary JSON, writes it to Saved/QAReports/, reloads it via FFileHelper::LoadFileToString, and asserts exact round-trip parity.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for JSON report export and readback verification.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray Checks;

FJsonObject CheckWorld;
CheckWorld.SetStringField("name", "WorldValid");
CheckWorld.SetBoolField("passed", true);
CheckWorld.SetNumberField("worldTimeSeconds", World.GetTimeSeconds());
Checks.AddObject(CheckWorld);

FJsonObject CheckActors;
CheckActors.SetStringField("name", "NonEmptyWorldActors");
CheckActors.SetBoolField("passed", AllActors.Num() > 0);
CheckActors.SetNumberField("actorCount", AllActors.Num());
Checks.AddObject(CheckActors);

FJsonObject Payload;
Payload.SetStringField("world", World.GetName());
Payload.SetNumberField("worldTimeSeconds", World.GetTimeSeconds());
Payload.SetNumberField("deltaSeconds", World.GetDeltaSeconds());
Payload.SetArrayField("checks", Checks);

FString Serialized = Payload.SaveToString(false);
FString ReportPath = FPaths::ProjectSavedDir() + "QAReports/RuntimeTelemetryExportCheck.json";

bool bSaved = FFileHelper::SaveStringToFile(Serialized, ReportPath);
FString LoadedBack = "";
bool bLoaded = FFileHelper::LoadFileToString(LoadedBack, ReportPath);
bool bExactMatch = bSaved && bLoaded && (Serialized == LoadedBack);

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("reportPath", ReportPath);
Report.SetBoolField("saved", bSaved);
Report.SetBoolField("loaded", bLoaded);
Report.SetNumberField("writtenBytes", Serialized.Len());
Report.SetNumberField("readBytes", LoadedBack.Len());
Report.SetBoolField("exactMatch", bExactMatch);

Log(f"JSON report export/readback verified (exactMatch={bExactMatch}, bytes={Serialized.Len()}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
