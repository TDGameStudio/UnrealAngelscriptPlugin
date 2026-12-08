/**
 * @version v1
 * @summary Audits serialized property tags against class default objects to identify DataAssets and Blueprints storing redundant default-equal property overrides.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SerializationMemory
 *
 * check-ser-property-tag-drift-against-cdo
 */
/**
 * @begin check-ser-property-tag-drift-against-cdo
 * @summary Uses FArchive property-tag capture and TFieldIterator reflection diffing against class default objects to flag assets with excessive redundant serialized properties.
 * @topic CodeMode
 */
const int32 RedundantPropThreshold = 20;

TArray<FAssetData> DataAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Data"), DataAssets, true);

FJsonArray RedundantAssets;
int32 AuditedAssets = 0;
int32 TotalRedundantTags = 0;

for (int32 Index = 0; Index < DataAssets.Num(); ++Index)
{
	UObject AssetObj = DataAssets[Index].GetAsset();
	if (AssetObj == nullptr)
	{
		continue;
	}

	UObject Archetype = AssetObj.GetArchetype();
	if (Archetype == nullptr)
	{
		continue;
	}
	AuditedAssets += 1;

	TArray<FName> SerializedTagNames;
	SerializationAudit::CollectSerializedPropertyTags(AssetObj, SerializedTagNames);

	int32 RedundantCount = 0;
	FJsonArray SampleRedundant;
	for (int32 t = 0; t < SerializedTagNames.Num(); ++t)
	{
		FName PropName = SerializedTagNames[t];
		FString AssetVal;
		FString DefaultVal;
		bool bGotAsset = CodeMode::Reflection::GetPropertyText(AssetObj, PropName, AssetVal);
		bool bGotDefault = CodeMode::Reflection::GetPropertyText(Archetype, PropName, DefaultVal);

		if (bGotAsset && bGotDefault && AssetVal.Equals(DefaultVal, ESearchCase::CaseSensitive))
		{
			RedundantCount += 1;
			if (SampleRedundant.Num() < 8)
			{
				SampleRedundant.AddString(FString::Format("{}", PropName));
			}
		}
	}

	TotalRedundantTags += RedundantCount;
	if (RedundantCount >= RedundantPropThreshold)
	{
		FJsonObject Item;
		Item.SetStringField("assetPath", AssetObj.GetPathName());
		Item.SetStringField("assetClass", AssetObj.GetClass().GetName());
		Item.SetNumberField("totalSerializedTags", SerializedTagNames.Num());
		Item.SetNumberField("redundantDefaultTags", RedundantCount);
		Item.SetArrayField("sampleRedundantProps", SampleRedundant);
		RedundantAssets.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedDataAssets", AuditedAssets);
Report.SetNumberField("totalRedundantTags", TotalRedundantTags);
Report.SetNumberField("flaggedAssetCount", RedundantAssets.Num());
Report.SetArrayField("flaggedAssets", RedundantAssets);

if (RedundantAssets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Property-tag audit found {} DataAssets serializing >= {} redundant default-equal properties.", RedundantAssets.Num(), RedundantPropThreshold);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} DataAssets with clean delta serialization against CDO defaults.", AuditedAssets);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
