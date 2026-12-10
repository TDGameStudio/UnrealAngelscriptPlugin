/**
 * @summary Validates JSON serialization of empty strings, whitespace-only values, punctuation keys, and zero-length arrays.
 * @topic CodeMode, GameTest, Shared, Safety, CodeModeBind, Status:SupportedNow, Fixture:SharedOnly, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:JsonUnicodeRoundTrip
 */

/**
 * @begin validate-empty-and-whitespace-json-field-keys
 * @summary Populates an FJsonObject with empty strings, whitespace variants, and empty arrays to verify schema stability.
 * @topic CodeMode
 */
FJsonArray EmptyItems;
FJsonObject EmptyNested;

FJsonObject Report;
Report.SetStringField("emptyValue", "");
Report.SetStringField("singleSpace", " ");
Report.SetStringField("tabAndSpaces", "\t   \t");
Report.SetStringField("asset.path/with:colons", "/Game/Maps/Empty:SubLevel.Actor_0");
Report.SetArrayField("emptyItems", EmptyItems);
Report.SetObjectField("emptyNested", EmptyNested);
Report.SetNumberField("zeroInt", 0);
Report.SetBoolField("falseFlag", false);

FString Output = Report.SaveToString(false);
UE_LOGFMT(LogAngelscript, Log, "Empty and whitespace JSON edge report serialized ({} chars).", Output.Len());
CodeMode::SetResultJson(Output);
/** @end */
