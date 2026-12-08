/**
 * @version v1
 * @summary Builds a level-wide inventory of all UActorComponent.ComponentTags and flags singleton tags that may indicate typos.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * list-component-tag-inventory
 */
/**
 * @begin list-component-tag-inventory
 * @summary Collects frequency counts of every component tag across all world actors and highlights tags appearing on only a single component.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TMap<FString, int32> TagHistogram;
int32 TaggedComponentCount = 0;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Actor = AllActors[ActorIndex];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UActorComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CompIndex = 0; CompIndex < Comps.Num(); ++CompIndex)
	{
		UActorComponent Comp = Comps[CompIndex];
		if (Comp == nullptr || Comp.ComponentTags.Num() == 0)
		{
			continue;
		}

		TaggedComponentCount += 1;
		for (int32 TagIdx = 0; TagIdx < Comp.ComponentTags.Num(); ++TagIdx)
		{
			FString TagStr = FString::Format("{}", Comp.ComponentTags[TagIdx]);
			if (TagHistogram.Contains(TagStr))
			{
				TagHistogram[TagStr] = TagHistogram[TagStr] + 1;
			}
			else
			{
				TagHistogram.Add(TagStr, 1);
			}
		}
	}
}

FJsonObject HistogramJson;
FJsonArray SingletonTags;
TArray<FString> TagHistogramKeys;
TagHistogram.GetKeys(TagHistogramKeys);
for (int32 KeyIdx = 0; KeyIdx < TagHistogramKeys.Num(); ++KeyIdx)
{
	FString Key = TagHistogramKeys[KeyIdx];
	int32 Value = TagHistogram[Key];
	HistogramJson.SetNumberField(Key, Value);
	if (Value == 1)
	{
		SingletonTags.AddString(Key);
	}
}

FJsonObject Report;
Report.SetNumberField("taggedComponentCount", TaggedComponentCount);
Report.SetNumberField("uniqueComponentTags", TagHistogram.Num());
Report.SetNumberField("singletonTagCount", SingletonTags.Num());
Report.SetObjectField("tagHistogram", HistogramJson);
Report.SetArrayField("singletonTags", SingletonTags);

UE_LOGFMT(LogAngelscript, Log, "Component tag inventory: {} unique tags across {} components ({} singletons).", TagHistogram.Num(), TaggedComponentCount, SingletonTags.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
