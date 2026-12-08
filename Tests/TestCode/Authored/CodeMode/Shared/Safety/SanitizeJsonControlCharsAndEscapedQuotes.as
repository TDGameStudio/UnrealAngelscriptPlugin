/**
 * @version v1
 * @summary Verifies JSON escaping of quotes, backslashes, newlines, tabs, and embedded JSON fragments in FJsonObject fields.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:JsonUnicodeRoundTrip
 *
 * sanitize-json-control-chars-and-escaped-quotes
 */
/**
 * @begin sanitize-json-control-chars-and-escaped-quotes
 * @summary Embeds Windows paths, quoted strings, multiline logs, and raw JSON fragments into FJsonObject fields and verifies valid serialization.
 * @topic CodeMode
 */
FString WindowsPath = "D:\\Workspace\\Content\\Maps\\Sub\"Quoted\"\\Level_Main.umap";
FString MultilineSnippet = "LineOne\n\tIndentedLineTwo\r\nLineThree \"quoted\" \\trailing\\";
FString EmbeddedJsonText = "{\"nestedKey\":\"value\\\"with\\\"quotes\",\"array\":[1,2,3]}";
FString BackslashRun = "\\\\\\\\double\\\\escaped\\\\";

FJsonObject Payload;
Payload.SetStringField("windowsPath", WindowsPath);
Payload.SetStringField("multilineSnippet", MultilineSnippet);
Payload.SetStringField("embeddedJsonText", EmbeddedJsonText);
Payload.SetStringField("backslashRun", BackslashRun);

FJsonArray SpecialTokens;
SpecialTokens.AddString("\"");
SpecialTokens.AddString("\\");
SpecialTokens.AddString("\t");
SpecialTokens.AddString("\n");
SpecialTokens.AddString("\r\n");
SpecialTokens.AddString("</script>");

FJsonObject Report;
Report.SetObjectField("payload", Payload);
Report.SetArrayField("specialTokens", SpecialTokens);
Report.SetNumberField("windowsPathLen", WindowsPath.Len());
Report.SetNumberField("multilineLen", MultilineSnippet.Len());

FString JsonOut = Report.SaveToString(false);
bool bStartsWithBrace = JsonOut.StartsWith("{");
bool bEndsWithBrace = JsonOut.EndsWith("}");
UE_LOGFMT(LogAngelscript, Log, "Escaped JSON length={} validEnvelope={}", JsonOut.Len(), bStartsWithBrace && bEndsWithBrace);

CodeMode::SetResultJson(JsonOut);
/** @end */
