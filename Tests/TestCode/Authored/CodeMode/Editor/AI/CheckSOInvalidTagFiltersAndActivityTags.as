/**
 * @version v1
 * @summary Audits USmartObjectDefinition ActivityTags, UserTagFilter, and ObjectTagFilter for unregistered GameplayTags and empty tag configurations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:SmartObjectInspect
 *
 * check-so-invalid-tag-filters-and-activity-tags
 */
/**
 * @begin check-so-invalid-tag-filters-and-activity-tags
 * @summary Validates ActivityTags, UserTagFilter, and per-slot tag filters on all USmartObjectDefinition assets under /Game against registered GameplayTags.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

FJsonArray Issues;
int32 ScannedDefs = 0;
int32 EmptyActivityTagCount = 0;
int32 UnregisteredTagCount = 0;
int32 InvalidQueryCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	if (Assets[Index].AssetClassPath.AssetName != FName("SmartObjectDefinition"))
	{
		continue;
	}

	USmartObjectDefinition Def = Cast<USmartObjectDefinition>(Assets[Index].GetAsset());
	if (Def == nullptr)
	{
		continue;
	}

	ScannedDefs += 1;
	TArray<FString> UnregisteredTags;
	bool bHasActivityTags = false;
	bool bValidUserTagFilter = true;
	bool bValidObjectTagFilter = true;
	SmartObjectAudit::ValidateDefinitionTags(Def, bHasActivityTags, bValidUserTagFilter, bValidObjectTagFilter, UnregisteredTags);

	if (!bHasActivityTags)
	{
		EmptyActivityTagCount += 1;
		FJsonObject Item;
		Item.SetStringField("definitionPath", Def.GetPathName());
		Item.SetStringField("issue", "EmptyActivityTags");
		Issues.AddObject(Item);
	}

	if (!bValidUserTagFilter || !bValidObjectTagFilter)
	{
		InvalidQueryCount += 1;
		FJsonObject Item;
		Item.SetStringField("definitionPath", Def.GetPathName());
		Item.SetBoolField("validUserTagFilter", bValidUserTagFilter);
		Item.SetBoolField("validObjectTagFilter", bValidObjectTagFilter);
		Item.SetStringField("issue", "InvalidTagFilterExpression");
		Issues.AddObject(Item);
	}

	for (int32 TIdx = 0; TIdx < UnregisteredTags.Num(); ++TIdx)
	{
		UnregisteredTagCount += 1;
		FJsonObject Item;
		Item.SetStringField("definitionPath", Def.GetPathName());
		Item.SetStringField("unregisteredTag", UnregisteredTags[TIdx]);
		Item.SetStringField("issue", "UnregisteredGameplayTag");
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedDefinitions", ScannedDefs);
Report.SetNumberField("emptyActivityTagCount", EmptyActivityTagCount);
Report.SetNumberField("invalidQueryCount", InvalidQueryCount);
Report.SetNumberField("unregisteredTagCount", UnregisteredTagCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} SmartObject tag issues ({} empty ActivityTags, {} invalid queries, {} unregistered tags).", Issues.Num(), EmptyActivityTagCount, InvalidQueryCount, UnregisteredTagCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} USmartObjectDefinition assets have valid ActivityTags and registered GameplayTag filters.", ScannedDefs);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
