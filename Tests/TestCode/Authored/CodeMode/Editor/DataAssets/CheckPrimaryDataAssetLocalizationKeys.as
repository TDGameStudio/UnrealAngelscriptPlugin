/**
 * @version v1
 * @summary Audits FText fields on UPrimaryDataAsset instances via FTextInspector for missing namespaces, culture-invariant text, and key collisions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:UMGTreeInspect
 *
 * check-primary-data-asset-localization-keys
 */
/**
 * @begin check-primary-data-asset-localization-keys
 * @summary Extracts FText localization metadata from UPrimaryDataAsset properties to enforce unique Namespace and Key pairs for translation.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

TMap<FString, FString> LocKeyOwner;
FJsonArray LocIssues;
int32 ScannedPrimaryAssets = 0;
int32 AuditedTextFields = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UPrimaryDataAsset PrimaryAsset = Cast<UPrimaryDataAsset>(Assets[Index].GetAsset());
	if (PrimaryAsset == nullptr)
	{
		continue;
	}

	ScannedPrimaryAssets += 1;
	TArray<FTextPropertyLocInfo> TextInfos;
	TextInspector::ExtractObjectTextProperties(PrimaryAsset, TextInfos);

	for (int32 TIdx = 0; TIdx < TextInfos.Num(); ++TIdx)
	{
		AuditedTextFields += 1;
		FTextPropertyLocInfo Info = TextInfos[TIdx];
		if (Info.SourceString.TrimStartAndEnd().IsEmpty())
		{
			continue;
		}

		if (Info.bIsCultureInvariant || Info.Namespace.IsEmpty() || Info.Key.IsEmpty())
		{
			FJsonObject Issue;
			Issue.SetStringField("assetPath", PrimaryAsset.GetPathName());
			Issue.SetStringField("propertyName", Info.PropertyName);
			Issue.SetStringField("reason", Info.bIsCultureInvariant ? "CultureInvariant" : "MissingNamespaceOrKey");
			LocIssues.AddObject(Issue);
			continue;
		}

		FString FullKey = Info.Namespace + "::" + Info.Key;
		FString ExistingOwner;
		if (LocKeyOwner.Find(FullKey, ExistingOwner) && ExistingOwner != PrimaryAsset.GetPathName())
		{
			FJsonObject Dup;
			Dup.SetStringField("assetPath", PrimaryAsset.GetPathName());
			Dup.SetStringField("propertyName", Info.PropertyName);
			Dup.SetStringField("reason", "DuplicateLocalizationKey");
			Dup.SetStringField("collidingAssetPath", ExistingOwner);
			Dup.SetStringField("locKey", FullKey);
			LocIssues.AddObject(Dup);
		}
		else
		{
			LocKeyOwner.Add(FullKey, PrimaryAsset.GetPathName());
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedPrimaryAssets", ScannedPrimaryAssets);
Report.SetNumberField("auditedTextFields", AuditedTextFields);
Report.SetNumberField("issueCount", LocIssues.Num());
Report.SetArrayField("localizationIssues", LocIssues);

if (LocIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} FText localization issues across {} fields in {} PrimaryDataAssets.", LocIssues.Num(), AuditedTextFields, ScannedPrimaryAssets);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} FText properties across {} PrimaryDataAssets have valid, unique localization keys.", AuditedTextFields, ScannedPrimaryAssets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
