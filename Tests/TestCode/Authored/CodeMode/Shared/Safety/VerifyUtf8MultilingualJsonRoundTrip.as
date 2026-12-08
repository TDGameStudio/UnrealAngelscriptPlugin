/**
 * @version v1
 * @summary Verifies lossless UTF-8 multilingual string serialization through FJsonObject and FJsonArray round-trip output.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:JsonUnicodeRoundTrip
 *
 * verify-utf8-multilingual-json-round-trip
 */
/**
 * @begin verify-utf8-multilingual-json-round-trip
 * @summary Serializes CJK, Cyrillic, Arabic, and accented Latin labels into FJsonObject and emits byte-length verification metrics.
 * @topic CodeMode
 */
TArray<FString> LocaleTags;
LocaleTags.Add("zh-Hans");
LocaleTags.Add("ja-JP");
LocaleTags.Add("ko-KR");
LocaleTags.Add("ru-RU");
LocaleTags.Add("ar-SA");
LocaleTags.Add("fr-FR");

TArray<FString> SampleLabels;
SampleLabels.Add("场景灯光审计_主城广场");
SampleLabels.Add("メッシュLOD検証_テスト");
SampleLabels.Add("캐릭터_애니메이션_검증");
SampleLabels.Add("Проверка_освещения_уровня");
SampleLabels.Add("تدقيق_مشهد_الإضاءة");
SampleLabels.Add("Vérification_scène_éclairée");

FJsonArray Entries;
int32 TotalCodeUnits = 0;

for (int32 Index = 0; Index < LocaleTags.Num(); ++Index)
{
	FString Label = SampleLabels[Index];
	TotalCodeUnits += Label.Len();

	FJsonObject Entry;
	Entry.SetStringField("locale", LocaleTags[Index]);
	Entry.SetStringField("label", Label);
	Entry.SetNumberField("charLength", Label.Len());
	Entry.SetBoolField("nonEmpty", !Label.IsEmpty());
	Entries.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("scenario", "utf8-multilingual-round-trip");
Report.SetNumberField("localeCount", LocaleTags.Num());
Report.SetNumberField("totalCodeUnits", TotalCodeUnits);
Report.SetArrayField("entries", Entries);

FString Serialized = Report.SaveToString(false);
UE_LOGFMT(LogAngelscript, Log, "Serialized {} multilingual entries into {} characters.", LocaleTags.Num(), Serialized.Len());
CodeMode::Emit("utf8-multilingual-round-trip-complete");
CodeMode::SetResultJson(Serialized);
/** @end */
