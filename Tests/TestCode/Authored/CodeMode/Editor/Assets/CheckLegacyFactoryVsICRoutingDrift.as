/**
 * @version v1
 * @summary Compares Interchange feature-flag CVars against legacy UFactory registrations to detect routing drift between Interchange and legacy asset importers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ImportPipeline
 *
 * check-legacy-factory-vs-ic-routing-drift
 */
/**
 * @begin check-legacy-factory-vs-ic-routing-drift
 * @summary Inspects Interchange.FeatureFlags.Import.* console variables alongside active UInterchangeTranslatorBase and UFactory handlers to flag ambiguous format routing.
 * @topic CodeMode
 */
TArray<FString> FormatCvarNames;
FormatCvarNames.Add("Interchange.FeatureFlags.Import.FBX");
FormatCvarNames.Add("Interchange.FeatureFlags.Import.GLTF");
FormatCvarNames.Add("Interchange.FeatureFlags.Import.OBJ");
FormatCvarNames.Add("Interchange.FeatureFlags.Import.PNG");
FormatCvarNames.Add("Interchange.FeatureFlags.Import.EXR");
FormatCvarNames.Add("Interchange.FeatureFlags.Import.WAV");

TArray<FString> FormatExts;
FormatExts.Add("fbx");
FormatExts.Add("gltf");
FormatExts.Add("obj");
FormatExts.Add("png");
FormatExts.Add("exr");
FormatExts.Add("wav");

FJsonArray RoutingMatrix;
FJsonArray DriftWarnings;

for (int32 i = 0; i < FormatCvarNames.Num(); ++i)
{
	FString CvarName = FormatCvarNames[i];
	FString Ext = FormatExts[i];

	int32 CvarVal = 0;
	bool bCvarFound = Console::TryGetIntCVar(CvarName, CvarVal);
	bool bInterchangeEnabled = bCvarFound && (CvarVal != 0);
	bool bHasInterchangeTranslator = InterchangeAudit::HasTranslatorForExtension(Ext);
	bool bHasLegacyFactory = FactoryAudit::HasLegacyFactoryForExtension(Ext);

	FJsonObject Row;
	Row.SetStringField("extension", Ext);
	Row.SetStringField("featureFlagCVar", CvarName);
	Row.SetBoolField("cvarFound", bCvarFound);
	Row.SetBoolField("interchangeFlagEnabled", bInterchangeEnabled);
	Row.SetBoolField("hasInterchangeTranslator", bHasInterchangeTranslator);
	Row.SetBoolField("hasLegacyFactory", bHasLegacyFactory);
	RoutingMatrix.AddObject(Row);

	if (bInterchangeEnabled && !bHasInterchangeTranslator)
	{
		Row.SetStringField("driftReason", "InterchangeFlagEnabledWithoutTranslator");
		DriftWarnings.AddObject(Row);
	}
	else if (!bInterchangeEnabled && !bHasLegacyFactory)
	{
		Row.SetStringField("driftReason", "NoActiveImporterForFormat");
		DriftWarnings.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetNumberField("checkedFormats", FormatExts.Num());
Report.SetNumberField("driftWarningCount", DriftWarnings.Num());
Report.SetArrayField("routingMatrix", RoutingMatrix);
Report.SetArrayField("driftWarnings", DriftWarnings);

if (DriftWarnings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Import routing audit detected {} format configurations with Interchange/legacy routing drift.", DriftWarnings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} audited import formats have consistent Interchange/legacy routing.", FormatExts.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
