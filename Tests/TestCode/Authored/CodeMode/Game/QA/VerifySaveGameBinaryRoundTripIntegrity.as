/**
 * @version v1
 * @summary Verify USaveGame binary serialization round-trip integrity by saving a live snapshot, reloading it, and diffing property hashes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-save-game-binary-round-trip-integrity
 */
/**
 * @begin verify-save-game-binary-round-trip-integrity
 * @summary Captures the active USaveGame object, serializes it to memory bytes, deserializes a fresh instance, and compares JSON property dumps for exact parity.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for USaveGame binary round-trip verification.");
}

USaveGame LiveSave = SaveGameDebug::CaptureCurrentWorldSaveObject(World);
if (LiveSave == nullptr)
{
	Throw("SaveGameDebug::CaptureCurrentWorldSaveObject returned nullptr.");
}

FString BeforeJson = Reflection::DumpObjectPropertiesToJson(LiveSave);
FString BeforeHash = SaveGameDebug::ComputePropertyDigestSha256(LiveSave);

int32 SerializedBytes = 0;
USaveGame ReloadedSave = SaveGameDebug::RoundTripSerializeToMemory(LiveSave, SerializedBytes);
bool bReloadedOk = (ReloadedSave != nullptr && SerializedBytes > 0);

FString AfterHash;
bool bParityMatch = false;
int32 DiffFieldCount = 0;
if (bReloadedOk)
{
	AfterHash = SaveGameDebug::ComputePropertyDigestSha256(ReloadedSave);
	bParityMatch = (BeforeHash == AfterHash);
	DiffFieldCount = SaveGameDebug::CountPropertyDiffs(LiveSave, ReloadedSave);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetStringField("saveClass", LiveSave.GetClass().GetName());
Report.SetNumberField("serializedBytes", SerializedBytes);
Report.SetNumberField("beforeJsonBytes", BeforeJson.Len());
Report.SetStringField("beforeSha256", BeforeHash);
Report.SetStringField("afterSha256", AfterHash);
Report.SetNumberField("diffFieldCount", DiffFieldCount);
Report.SetBoolField("roundTripPassed", bReloadedOk && bParityMatch && DiffFieldCount == 0);

UE_LOGFMT(LogAngelscript, Log, "USaveGame round-trip check serialized {} bytes (parity={}, diffs={}).", SerializedBytes, bParityMatch, DiffFieldCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
