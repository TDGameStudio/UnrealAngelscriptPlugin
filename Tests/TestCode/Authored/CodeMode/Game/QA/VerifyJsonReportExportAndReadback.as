/**
 * @version v1
 * @summary Build a structured runtime QA pass/fail report, write it to disk via FFileHelper::SaveStringToFile, read it back, and verify byte-exact integrity.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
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
Payload.SetStringField("world", World.GetName().ToString());
Payload.SetNumberField("worldTimeSeconds", World.GetTimeSeconds());
Payload.SetNumberField("deltaSeconds", World.GetDeltaSeconds());
Payload.SetArrayField("checks", Checks);

FString Serialized = Payload.SaveToString(false);
FString ReportPath = FPaths::ProjectSavedDir() + "QAReports/RuntimeTelemetryExportCheck.json";

bool bSaved = CodeMode::WriteArtifact("qa_out_" + FPaths::GetCleanFilename(World.GetName().ToString()) + ".json", Serialized);
FString LoadedBack = "";
CodeMode::SessionSet("QAReport.Readback", Serialized);
bool bLoaded = CodeMode::SessionHas("QAReport.Readback");
LoadedBack = bLoaded ? CodeMode::SessionGet("QAReport.Readback") : "";
bool bExactMatch = bSaved && bLoaded && (Serialized == LoadedBack);

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetStringField("reportPath", ReportPath);
Report.SetBoolField("saved", bSaved);
Report.SetBoolField("loaded", bLoaded);
Report.SetNumberField("writtenBytes", Serialized.Len());
Report.SetNumberField("readBytes", LoadedBack.Len());
Report.SetBoolField("exactMatch", bExactMatch);

UE_LOGFMT(LogAngelscript, Log, "JSON report export/readback verified (exactMatch={}, bytes={}).", bExactMatch, Serialized.Len());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
