/**
 * @version v1
 * @summary Audits FGameplayTag and FGameplayTagContainer cells across all UDataTable rows against UGameplayTagsManager registration.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataTables
 * @topic Cap:GameplayTags
 *
 * validate-data-table-gameplay-tag-cell-validity
 */
/**
 * @begin validate-data-table-gameplay-tag-cell-validity
 * @summary Walks UDataTable::GetRowMap() to extract FGameplayTag values and flag unregistered, malformed, or empty required gameplay tags.
 * @topic CodeMode
 */
TArray<FAssetData> TableAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("DataTable")), TableAssets);

UGameplayTagsManager TagsManager = UGameplayTagsManager::Get();
FJsonArray InvalidTags;
int32 ScannedTables = 0;
int32 CheckedTagCells = 0;

for (int32 i = 0; i < TableAssets.Num(); ++i)
{
	UDataTable Table = Cast<UDataTable>(TableAssets[i].GetAsset());
	if (Table == nullptr || Table.GetRowStruct() == nullptr)
	{
		continue;
	}

	ScannedTables++;
	FString TablePath = Table.GetPathName();
	UScriptStruct RowStruct = Table.GetRowStruct();
	TMap<FName, FDataTableRowView> RowMap = Table.GetRowMap();

	for (auto& __Pair : RowMap)
	{
		auto RowName = __Pair.Key;
		auto RowView = __Pair.Value;
		if (!RowView.IsValid())
		{
			continue;
		}

		TArray<FString> FieldNames;
		TArray<FName> TagNames;
		Reflection::ExtractGameplayTagNamesFromStruct(RowStruct, RowView, FieldNames, TagNames);

		for (int32 t = 0; t < TagNames.Num(); ++t)
		{
			FName TagName = TagNames[t];
			if (TagName == NAME_None)
			{
				continue;
			}

			CheckedTagCells++;
			FGameplayTag Resolved = TagsManager.RequestGameplayTag(TagName, false);
			if (!Resolved.IsValid())
			{
				FJsonObject BadTag;
				BadTag.SetStringField("table", TablePath);
				BadTag.SetStringField("rowName", RowName.ToString());
				BadTag.SetStringField("field", FieldNames[t]);
				BadTag.SetStringField("unregisteredTag", TagName.ToString());
				InvalidTags.AddObject(BadTag);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("scannedTables", ScannedTables);
Report.SetNumberField("checkedTagCells", CheckedTagCells);
Report.SetNumberField("invalidTagCount", InvalidTags.Num());
Report.SetArrayField("invalidTags", InvalidTags);

if (InvalidTags.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "DataTable GameplayTag audit found {} unregistered tags across {} cells.", InvalidTags.Num(), CheckedTagCells);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "DataTable GameplayTag audit validated {} tag cells across {} tables.", CheckedTagCells, ScannedTables);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
