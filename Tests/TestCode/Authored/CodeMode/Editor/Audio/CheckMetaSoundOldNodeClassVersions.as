/**
 * @version v1
 * @summary Audits MetaSound documents for deprecated node class versions or unregistered node dependencies.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimAudioNiagara
 * @topic Cap:ClangAutoBind
 *
 * check-meta-sound-old-node-class-versions
 */
/**
 * @begin check-meta-sound-old-node-class-versions
 * @summary Inspects FMetasoundFrontendDocument Dependencies for deprecated major versions and missing node registry entries.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Audio"), Assets, true);

FJsonArray OutdatedAssets;
int32 ScannedCount = 0;
int32 DeprecatedDepTotal = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UObject AssetObj = Assets[Index].GetAsset();
	if (Cast<UMetaSoundSource>(AssetObj) == nullptr && Cast<UMetaSoundPatch>(AssetObj) == nullptr)
	{
		continue;
	}

	ScannedCount += 1;
	FMetasoundFrontendDocument Doc = AudioAudit::InspectMetaSoundDocument(AssetObj);
	FJsonArray BadDeps;

	for (int32 DepIdx = 0; DepIdx < Doc.Dependencies.Num(); ++DepIdx)
	{
		FMetasoundFrontendClass DepClass = Doc.Dependencies[DepIdx];
		FMetasoundFrontendClassMetadata Meta = DepClass.Metadata;
		bool bDeprecated = AudioAudit::IsMetaSoundNodeClassDeprecated(Meta.GetClassName(), Meta.GetVersion());
		bool bMissing = !AudioAudit::IsMetaSoundNodeClassRegistered(Meta.GetClassName(), Meta.GetVersion());

		if (bDeprecated || bMissing)
		{
			DeprecatedDepTotal += 1;
			FJsonObject DepJson;
			DepJson.SetStringField("className", FString::Format("{}", Meta.GetClassName().ToString()));
			DepJson.SetNumberField("majorVersion", Meta.GetVersion().Major);
			DepJson.SetNumberField("minorVersion", Meta.GetVersion().Minor);
			DepJson.SetBoolField("deprecated", bDeprecated);
			DepJson.SetBoolField("missingFromRegistry", bMissing);
			BadDeps.AddObject(DepJson);
		}
	}

	if (BadDeps.Num() > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("asset", AssetObj.GetPathName());
		Entry.SetNumberField("issueCount", BadDeps.Num());
		Entry.SetArrayField("dependencies", BadDeps);
		OutdatedAssets.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedMetaSounds", ScannedCount);
Report.SetNumberField("outdatedAssetCount", OutdatedAssets.Num());
Report.SetNumberField("totalBadDependencies", DeprecatedDepTotal);
Report.SetArrayField("outdatedAssets", OutdatedAssets);

UE_LOGFMT(LogAngelscript, Log, "Audited {} MetaSounds for node versions; {} assets reference {} deprecated or missing nodes.", ScannedCount, OutdatedAssets.Num(), DeprecatedDepTotal);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
