/**
 * @version v1
 * @summary Audits FGameplayTag and FGameplayTagContainer properties on active world actors for unregistered or stale tag references.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GameplayTags
 * @topic Cap:FPropertyBridge
 *
 * check-g-tag-cont-empty-and-duplicate-entries
 */
/**
 * @begin check-g-tag-cont-empty-and-duplicate-entries
 * @summary Reflects FGameplayTag and FGameplayTagContainer fields on live world actors and components to flag invalid or unregistered tags.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for actor GameplayTag property audit.");
}

UGameplayTagsManager TagsManager = UGameplayTagsManager::Get();
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray InvalidTagProps;
int32 CheckedProperties = 0;

for (int32 i = 0; i < AllActors.Num(); ++i)
{
	AActor Actor = AllActors[i];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<FString> FieldNames;
	TArray<FName> TagValues;
	Reflection::ExtractGameplayTagNamesFromObject(Actor, FieldNames, TagValues);

	for (int32 t = 0; t < TagValues.Num(); ++t)
	{
		FName TagName = TagValues[t];
		if (TagName == NAME_None)
		{
			continue;
		}

		CheckedProperties++;
		FGameplayTag Resolved = TagsManager.RequestGameplayTag(TagName, false);
		if (!Resolved.IsValid())
		{
			FJsonObject InvalidItem;
			InvalidItem.SetStringField("actor", Actor.GetActorNameOrLabel());
			InvalidItem.SetStringField("class", Actor.GetClass().GetName());
			InvalidItem.SetStringField("property", FieldNames[t]);
			InvalidItem.SetStringField("unregisteredTag", TagName.ToString());
			InvalidTagProps.AddObject(InvalidItem);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("checkedTagValues", CheckedProperties);
Report.SetNumberField("invalidTagCount", InvalidTagProps.Num());
Report.SetArrayField("invalidTagProperties", InvalidTagProps);

UE_LOGFMT(LogAngelscript, Log, "Actor GameplayTag property audit in {}: checked {} tag values across {} actors; {} unregistered.", World.GetName(), CheckedProperties, AllActors.Num(), InvalidTagProps.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
