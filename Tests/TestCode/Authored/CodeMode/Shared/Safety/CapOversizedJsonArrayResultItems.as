/**
 * @version v1
 * @summary Exercises JSON result item-count and output-size capping by emitting a large array of structured audit records.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:OutputTruncation
 *
 * cap-oversized-json-array-result-items
 */
/**
 * @begin cap-oversized-json-array-result-items
 * @summary Populates an FJsonArray with 2500 synthetic asset audit objects and passes the serialized string to CodeMode::SetResultJson.
 * @topic CodeMode
 */
FJsonArray Records;
int32 TargetCount = 2500;

for (int32 Index = 0; Index < TargetCount; ++Index)
{
	FJsonObject Row;
	Row.SetNumberField("id", Index);
	Row.SetStringField("packagePath", f"/Game/SyntheticAudit/Sector_{Index % 32}/Asset_{Index}");
	Row.SetNumberField("memoryKb", (Index * 13) % 4096);
	Row.SetBoolField("flagged", (Index % 7) == 0);
	Records.AddObject(Row);
}

FJsonObject Report;
Report.SetNumberField("recordCount", Records.Num());
Report.SetArrayField("records", Records);

FString Serialized = Report.SaveToString(false);
Log(f"Generated JSON array report with {Records.Num()} items ({Serialized.Len()} chars).");
CodeMode::SetResultJson(Serialized);
/** @end */
