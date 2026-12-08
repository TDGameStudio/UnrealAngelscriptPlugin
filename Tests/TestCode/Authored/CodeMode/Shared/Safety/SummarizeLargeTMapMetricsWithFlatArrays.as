/**
 * @version v1
 * @summary Aggregates a large TMap of module memory budgets and extracts top hotspots using flat parallel arrays without nested containers.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ContainerBoundary
 *
 * summarize-large-tmap-metrics-with-flat-arrays
 */
/**
 * @begin summarize-large-tmap-metrics-with-flat-arrays
 * @summary Populates 256 TMap<FName, int32> entries, iterates key-value pairs cleanly, and extracts the top five memory hotspots.
 * @topic CodeMode
 */
TMap<FName, int32> ModuleMemoryKB;
for (int32 Index = 0; Index < 256; ++Index)
{
	FName ModuleName = FName(FString::Format("RuntimeModule_{}", Index));
	int32 CostKB = ((Index * 73 + 19) % 4096) + 128;
	ModuleMemoryKB.Add(ModuleName, CostKB);
}

TArray<FName> FlatKeys;
TArray<int32> FlatValues;
int64 TotalKB = 0;

TArray<FName> ModuleMemoryKB_Keys;
ModuleMemoryKB.GetKeys(ModuleMemoryKB_Keys);
for (int32 ModuleMemoryKB_Idx = 0; ModuleMemoryKB_Idx < ModuleMemoryKB_Keys.Num(); ++ModuleMemoryKB_Idx)
{
	FName Key = ModuleMemoryKB_Keys[ModuleMemoryKB_Idx];
	int32 Value = ModuleMemoryKB[Key];
	FlatKeys.Add(Key);
	FlatValues.Add(Value);
	TotalKB += Value;
}

const int32 TopLimit = 5;
FJsonArray TopHotspots;
TSet<int32> PickedIndices;

for (int32 Rank = 0; Rank < TopLimit; ++Rank)
{
	int32 BestIdx = -1;
	int32 BestValue = -1;
	for (int32 Idx = 0; Idx < FlatValues.Num(); ++Idx)
	{
		if (PickedIndices.Contains(Idx))
		{
			continue;
		}
		if (FlatValues[Idx] > BestValue)
		{
			BestValue = FlatValues[Idx];
			BestIdx = Idx;
		}
	}
	if (BestIdx >= 0)
	{
		PickedIndices.Add(BestIdx);
		FJsonObject Item;
		Item.SetStringField("module", FlatKeys[BestIdx].ToString());
		Item.SetNumberField("memoryKB", BestValue);
		TopHotspots.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("moduleCount", ModuleMemoryKB.Num());
Report.SetNumberField("totalMemoryKB", float64(TotalKB));
Report.SetArrayField("topHotspots", TopHotspots);

UE_LOGFMT(LogAngelscript, Log, "Summarized {} TMap entries totaling {} KB.", ModuleMemoryKB.Num(), TotalKB);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
