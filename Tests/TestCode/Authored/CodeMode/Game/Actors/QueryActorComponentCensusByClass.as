/**
 * @version v1
 * @summary Builds a world-wide census of every UActorComponent grouped by class name and flags actors with heavy component counts.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * query-actor-component-census-by-class
 */
/**
 * @begin query-actor-component-census-by-class
 * @summary Enumerates all UActorComponent instances across every actor in the current world and emits per-class counts plus heavy-actor alerts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for component census.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TMap<FString, int32> ClassHistogram;
FJsonArray HeavyActors;
int32 TotalComponents = 0;
int32 HeavyThreshold = 12;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Current = AllActors[ActorIndex];
	if (Current == nullptr)
	{
		continue;
	}

	TArray<UActorComponent> Components;
	Current.GetComponentsByClass(Components);
	TotalComponents += Components.Num();

	if (Components.Num() >= HeavyThreshold)
	{
		FJsonObject HeavyItem;
		HeavyItem.SetStringField("actor", Current.GetActorNameOrLabel());
		HeavyItem.SetStringField("class", FString::Format("{}", Current.GetClass().GetName()));
		HeavyItem.SetNumberField("componentCount", Components.Num());
		HeavyActors.AddObject(HeavyItem);
	}

	for (int32 CompIndex = 0; CompIndex < Components.Num(); ++CompIndex)
	{
		UActorComponent Comp = Components[CompIndex];
		if (Comp == nullptr)
		{
			continue;
		}

		FString CompClassName = FString::Format("{}", Comp.GetClass().GetName());
		if (ClassHistogram.Contains(CompClassName))
		{
			ClassHistogram[CompClassName] = ClassHistogram[CompClassName] + 1;
		}
		else
		{
			ClassHistogram.Add(CompClassName, 1);
		}
	}
}

FJsonObject HistogramJson;
TArray<FString> ClassHistogramKeys;
ClassHistogram.GetKeys(ClassHistogramKeys);
for (int32 KeyIdx = 0; KeyIdx < ClassHistogramKeys.Num(); ++KeyIdx)
{
	FString Key = ClassHistogramKeys[KeyIdx];
	int32 Value = ClassHistogram[Key];
	HistogramJson.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("actorCount", AllActors.Num());
Report.SetNumberField("totalComponentCount", TotalComponents);
Report.SetNumberField("uniqueComponentClasses", ClassHistogram.Num());
Report.SetObjectField("classHistogram", HistogramJson);
Report.SetArrayField("heavyActors", HeavyActors);

UE_LOGFMT(LogAngelscript, Log, "Component census in {}: {} components across {} actors ({} classes).", World.GetName(), TotalComponents, AllActors.Num(), ClassHistogram.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
