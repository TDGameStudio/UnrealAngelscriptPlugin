/**
 * @version v1
 * @summary Audits UInterchangeManager registered translators and supported file formats to verify FBX, glTF, USD, and Texture translator coverage.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ImportPipeline
 *
 * check-ic-translator-registration-and-priority
 */
/**
 * @begin check-ic-translator-registration-and-priority
 * @summary Queries UInterchangeManager for registered UInterchangeTranslatorBase classes and validates that required studio formats map to active translators.
 * @topic CodeMode
 */
TArray<FString> RequiredFormats;
RequiredFormats.Add("fbx");
RequiredFormats.Add("gltf");
RequiredFormats.Add("glb");
RequiredFormats.Add("usd");
RequiredFormats.Add("png");
RequiredFormats.Add("exr");

TArray<FInterchangeTranslatorRecord> Translators;
InterchangeAudit::GetRegisteredTranslators(Translators);

TSet<FString> CoveredFormats;
FJsonArray TranslatorList;

for (int32 i = 0; i < Translators.Num(); ++i)
{
	FInterchangeTranslatorRecord Rec = Translators[i];
	FJsonArray FormatsJson;
	for (int32 f = 0; f < Rec.SupportedExtensions.Num(); ++f)
	{
		FString Ext = Rec.SupportedExtensions[f].ToLower();
		CoveredFormats.Add(Ext);
		FormatsJson.AddString(Ext);
	}

	FJsonObject Obj;
	Obj.SetStringField("translatorClass", Rec.ClassName);
	Obj.SetBoolField("canImport", Rec.bCanImport);
	Obj.SetNumberField("extensionCount", Rec.SupportedExtensions.Num());
	Obj.SetArrayField("extensions", FormatsJson);
	TranslatorList.AddObject(Obj);
}

FJsonArray MissingRequiredFormats;
for (int32 r = 0; r < RequiredFormats.Num(); ++r)
{
	if (!CoveredFormats.Contains(RequiredFormats[r]))
	{
		MissingRequiredFormats.AddString(RequiredFormats[r]);
	}
}

FJsonObject Report;
Report.SetNumberField("registeredTranslatorCount", Translators.Num());
Report.SetNumberField("coveredFormatCount", CoveredFormats.Num());
Report.SetNumberField("missingRequiredFormatCount", MissingRequiredFormats.Num());
Report.SetArrayField("missingRequiredFormats", MissingRequiredFormats);
Report.SetArrayField("translators", TranslatorList);

if (MissingRequiredFormats.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Interchange translator audit found {} required studio formats with no registered translator.", MissingRequiredFormats.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Interchange manager has {} translators covering all {} required studio formats.", Translators.Num(), RequiredFormats.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
