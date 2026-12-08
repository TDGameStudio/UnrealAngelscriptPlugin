/**
 * @version v1
 * @summary Validates UInterchangeBaseNodeContainer metadata attributes preserved on imported assets to ensure DCC provenance fields survive translation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ImportPipeline
 *
 * check-ic-custom-node-container-schemas
 */
/**
 * @begin check-ic-custom-node-container-schemas
 * @summary Inspects UInterchangeAssetImportData node containers on /Game/Art/Characters assets for required DCC provenance attributes (CreatorApplication, AxisSystem, UnitScale).
 * @topic CodeMode
 */
TArray<FString> RequiredAttributes;
RequiredAttributes.Add("CreatorApplication");
RequiredAttributes.Add("AxisSystem");
RequiredAttributes.Add("UnitScale");

TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Art/Characters"), Assets, true);

FJsonArray IncompleteSchemas;
int32 InterchangeAssetsAudited = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UObject Obj = Assets[Index].GetAsset();
	if (Obj == nullptr)
	{
		continue;
	}

	TArray<FString> PresentKeys;
	if (!InterchangeAudit::GetAssetNodeContainerAttributeKeys(Obj, PresentKeys))
	{
		continue;
	}
	InterchangeAssetsAudited += 1;

	TSet<FString> KeySet;
	for (int32 k = 0; k < PresentKeys.Num(); ++k)
	{
		KeySet.Add(PresentKeys[k]);
	}

	FJsonArray MissingAttrs;
	for (int32 r = 0; r < RequiredAttributes.Num(); ++r)
	{
		if (!KeySet.Contains(RequiredAttributes[r]))
		{
			MissingAttrs.AddString(RequiredAttributes[r]);
		}
	}

	if (MissingAttrs.Num() > 0)
	{
		FJsonObject Item;
		Item.SetStringField("assetPath", Obj.GetPathName());
		Item.SetNumberField("presentKeyCount", PresentKeys.Num());
		Item.SetArrayField("missingAttributes", MissingAttrs);
		IncompleteSchemas.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", Assets.Num());
Report.SetNumberField("interchangeAssetsAudited", InterchangeAssetsAudited);
Report.SetNumberField("incompleteSchemaCount", IncompleteSchemas.Num());
Report.SetArrayField("incompleteSchemas", IncompleteSchemas);

if (IncompleteSchemas.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Interchange node-container schema audit found {} assets missing required DCC provenance attributes.", IncompleteSchemas.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Interchange-imported character assets preserve complete DCC provenance schemas.", InterchangeAssetsAudited);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
