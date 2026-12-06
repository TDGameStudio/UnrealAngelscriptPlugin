/**
 * @version v1
 * @summary Compare GUObjectArray class histograms before and after a full GC pass to verify collectible garbage reclamation per UClass.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * diff-gu-object-array-histogram-after-soak
 */
/**
 * @begin diff-gu-object-array-histogram-after-soak
 * @summary Snapshots MemoryDebug::GetUObjectHistogram() before and after GCDebug::CollectGarbage(true) and reports classes freed or retained.
 * @topic CodeMode
 */
TMap<FString, int32> BeforeHist;
MemoryDebug::GetUObjectHistogram(BeforeHist);

GCDebug::CollectGarbage(true);

TMap<FString, int32> AfterHist;
MemoryDebug::GetUObjectHistogram(AfterHist);

FJsonArray ReclaimedClasses;
FJsonArray GrownClasses;
int32 TotalReclaimed = 0;
int32 TotalGrown = 0;

for (auto Key, auto BeforeVal : BeforeHist)
{
	int32 AfterVal = AfterHist.Contains(Key) ? AfterHist[Key] : 0;
	int32 Delta = AfterVal - BeforeVal;
	if (Delta < 0)
	{
		TotalReclaimed += -Delta;
		if (ReclaimedClasses.Num() < 25)
		{
			FJsonObject Row;
			Row.SetStringField("className", Key);
			Row.SetNumberField("before", BeforeVal);
			Row.SetNumberField("after", AfterVal);
			Row.SetNumberField("reclaimed", -Delta);
			ReclaimedClasses.AddObject(Row);
		}
	}
	else if (Delta > 0)
	{
		TotalGrown += Delta;
		FJsonObject Row;
		Row.SetStringField("className", Key);
		Row.SetNumberField("before", BeforeVal);
		Row.SetNumberField("after", AfterVal);
		Row.SetNumberField("growth", Delta);
		GrownClasses.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetNumberField("classesTrackedBefore", BeforeHist.Num());
Report.SetNumberField("classesTrackedAfter", AfterHist.Num());
Report.SetNumberField("totalObjectsReclaimed", TotalReclaimed);
Report.SetNumberField("totalObjectsGrown", TotalGrown);
Report.SetArrayField("reclaimedClasses", ReclaimedClasses);
Report.SetArrayField("grownClasses", GrownClasses);

Log(f"GC histogram diff: reclaimed {TotalReclaimed} UObjects, unexpected growth {TotalGrown} across {BeforeHist.Num()} classes.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
