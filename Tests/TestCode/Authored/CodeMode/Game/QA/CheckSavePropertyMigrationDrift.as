/**
 * @version v1
 * @summary Audit USaveGame subclass FProperty fields via reflection dump to flag NaN numbers, empty required profile IDs, or uninitialized defaults.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * check-save-property-migration-drift
 */
/**
 * @begin check-save-property-migration-drift
 * @summary Reflects over the active USaveGame object using Reflection::DiffAgainstArchetype and Reflection::GetEditorPropertyText to detect NaN or blank required fields.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for USaveGame reflected property audit.");
}

USaveGame ActiveSave = SaveGameDebug::CaptureCurrentWorldSaveObject(World);
if (ActiveSave == nullptr)
{
	Throw("Could not obtain active USaveGame instance for property audit.");
}

FString ProfileId = CodeMode::Reflection::GetPropertyText(ActiveSave, FName("ProfileId"));
FString LastMapName = CodeMode::Reflection::GetPropertyText(ActiveSave, FName("LastSavedMapName"));
FString FullDump = Reflection::DumpObjectPropertiesToJson(ActiveSave);
FString ArchetypeDiff = Reflection::DiffAgainstArchetype(ActiveSave);

bool bMissingProfileId = ProfileId.IsEmpty();
bool bMissingMapName = LastMapName.IsEmpty();
bool bContainsNan = FullDump.Contains("NaN") || FullDump.Contains("Infinity");
bool bUnmodifiedFromCdo = ArchetypeDiff.Len() <= 2;

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("saveClass", ActiveSave.GetClass().GetName());
Report.SetBoolField("missingProfileId", bMissingProfileId);
Report.SetBoolField("missingLastMapName", bMissingMapName);
Report.SetBoolField("containsNonFiniteFloat", bContainsNan);
Report.SetBoolField("unmodifiedFromCdo", bUnmodifiedFromCdo);
Report.SetNumberField("archetypeDiffBytes", ArchetypeDiff.Len());
Report.SetBoolField("passed", !bMissingProfileId && !bMissingMapName && !bContainsNan && !bUnmodifiedFromCdo);

UE_LOGFMT(LogAngelscript, Log, "SaveGame property reflection audit inspected {} (NaN={}, diffBytes={}).", ActiveSave.GetClass().GetName(), bContainsNan, ArchetypeDiff.Len());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
