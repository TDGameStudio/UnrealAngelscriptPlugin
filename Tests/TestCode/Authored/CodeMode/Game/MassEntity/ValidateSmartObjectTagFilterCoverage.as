/**
 * @summary Audits GameplayTag coverage across registered SmartObject slots to identify untagged slots and tag distribution skew.
 * @topic CodeMode, GameHost, Game, MassEntity, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:SmartObjects
 */

/**
 * @begin validate-smart-object-tag-filter-coverage
 * @summary Aggregates activity tags on all USmartObjectSubsystem slots and flags slots missing activity tags required by AI queries.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for SmartObject tag coverage audit.");
}

USmartObjectSubsystem SOSubsystem = SmartObjectDebug::GetSubsystem(World);
if (SOSubsystem == nullptr)
{
	Throw("USmartObjectSubsystem is not initialized in this world.");
}

TArray<FSmartObjectSlotTagInfo> SlotTags;
SmartObjectDebug::GetSlotTagInfos(SOSubsystem, SlotTags);

TMap<FString, int32> ActivityTagHistogram;
FJsonArray UntaggedSlots;

for (int32 Index = 0; Index < SlotTags.Num(); ++Index)
{
	FSmartObjectSlotTagInfo Info = SlotTags[Index];
	if (Info.ActivityTagNames.Num() == 0)
	{
		FJsonObject Item;
		Item.SetStringField("ownerActor", Info.OwnerActorName);
		Item.SetNumberField("slotIndex", Info.SlotIndex);
		Item.SetStringField("definitionName", Info.DefinitionAssetName);
		UntaggedSlots.AddObject(Item);
		continue;
	}

	for (int32 TagIdx = 0; TagIdx < Info.ActivityTagNames.Num(); ++TagIdx)
	{
		FString TagName = Info.ActivityTagNames[TagIdx];
		int32 Count = 0;
		if (ActivityTagHistogram.Find(TagName, Count))
		{
			ActivityTagHistogram[TagName] = Count + 1;
		}
		else
		{
			ActivityTagHistogram.Add(TagName, 1);
		}
	}
}

FJsonObject TagCountsObj;
for (auto& __Pair : ActivityTagHistogram)
{
	auto TagName = __Pair.Key;
	auto SlotCount = __Pair.Value;
	TagCountsObj.SetNumberField(TagName, SlotCount);
}

FJsonObject Report;
Report.SetNumberField("totalSlots", SlotTags.Num());
Report.SetNumberField("uniqueActivityTags", ActivityTagHistogram.Num());
Report.SetNumberField("untaggedSlotCount", UntaggedSlots.Num());
Report.SetObjectField("activityTagHistogram", TagCountsObj);
Report.SetArrayField("untaggedSlots", UntaggedSlots);

UE_LOGFMT(LogAngelscript, Log, "SmartObject tag coverage: {} unique tags, {} untagged slots out of {}.", ActivityTagHistogram.Num(), UntaggedSlots.Num(), SlotTags.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
