/**
 * @version v1
 * @summary Accumulates a deduplicated list of discovered UActorComponent subclass names across turns using CodeMode::SessionGet and SessionSet.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Cap:SessionScratchpad
 *
 * accumulate-deduplicated-class-list-across-turns
 */
/**
 * @begin accumulate-deduplicated-class-list-across-turns
 * @summary Merges newly scanned UActorComponent class names into a comma-separated CodeMode Session store while tracking newly added entries.
 * @topic CodeMode
 */
FString ListKey = "accumulated_component_names";
FString ExistingCsv = CodeMode::SessionHas(ListKey) ? CodeMode::SessionGet(ListKey) : "";

TArray<FString> ExistingParts;
if (!ExistingCsv.IsEmpty())
{
	ExistingCsv.ParseIntoArray(ExistingParts, ",", true);
}

TMap<FString, bool> SeenNames;
TArray<FString> OrderedNames;
for (int32 Index = 0; Index < ExistingParts.Num(); ++Index)
{
	if (!SeenNames.Contains(ExistingParts[Index]))
	{
		SeenNames.Add(ExistingParts[Index], true);
		OrderedNames.Add(ExistingParts[Index]);
	}
}

TArray<UClass> CompClasses;
UClass::GetAllSubclassesOf(UActorComponent::StaticClass(), CompClasses);

int32 NewlyAddedCount = 0;
int32 MaxBatchAdditions = 15;
FJsonArray AddedThisTurn;

for (int32 Index = 0; Index < CompClasses.Num() && NewlyAddedCount < MaxBatchAdditions; ++Index)
{
	UClass Cls = CompClasses[Index];
	if (Cls == nullptr)
	{
		continue;
	}

	FString Name = Cls.GetName();
	if (!SeenNames.Contains(Name))
	{
		SeenNames.Add(Name, true);
		OrderedNames.Add(Name);
		AddedThisTurn.AddString(Name);
		NewlyAddedCount += 1;
	}
}

FString MergedCsv = FString::Join(OrderedNames, ",");
CodeMode::SessionSet(ListKey, MergedCsv);

FJsonObject Report;
Report.SetNumberField("priorCount", ExistingParts.Num());
Report.SetNumberField("newlyAddedCount", NewlyAddedCount);
Report.SetNumberField("totalAccumulatedCount", OrderedNames.Num());
Report.SetNumberField("serializedBytes", MergedCsv.Len());
Report.SetArrayField("addedThisTurn", AddedThisTurn);

Log(f"Accumulated {OrderedNames.Num()} unique component classes in session (+{NewlyAddedCount} this turn).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
