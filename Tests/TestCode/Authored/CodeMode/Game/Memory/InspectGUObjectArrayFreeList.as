/**
 * @version v1
 * @summary Measure GUObjectArray slot fragmentation by comparing allocated high-water mark against active objects and free list holes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * inspect-gu-object-array-free-list
 */
/**
 * @begin inspect-gu-object-array-free-list
 * @summary Inspects GUObjectArray high-water mark, null/free holes, and permanent region size to quantify object table sparsity.
 * @topic CodeMode
 */
int32 HighWaterMark = GUObjectArray::GetObjectArrayNum();
int32 MaxCapacity = GUObjectArray::GetMaxObjects();
int32 PermanentCount = GUObjectArray::GetObjectArrayNumPermanent();
int32 LiveSlots = 0;
int32 NullHoles = 0;
int32 LongestHoleRun = 0;
int32 CurrentHoleRun = 0;

for (int32 SlotIdx = 0; SlotIdx < HighWaterMark; ++SlotIdx)
{
	UObject Obj = GUObjectArray::IndexToObject(SlotIdx);
	if (Obj == nullptr)
	{
		NullHoles += 1;
		CurrentHoleRun += 1;
		if (CurrentHoleRun > LongestHoleRun)
		{
			LongestHoleRun = CurrentHoleRun;
		}
	}
	else
	{
		LiveSlots += 1;
		CurrentHoleRun = 0;
	}
}

float SparsityPct = HighWaterMark > 0 ? (float(NullHoles) / float(HighWaterMark)) * 100.0f : 0.0f;

FJsonObject Report;
Report.SetNumberField("maxCapacity", MaxCapacity);
Report.SetNumberField("highWaterMark", HighWaterMark);
Report.SetNumberField("permanentObjects", PermanentCount);
Report.SetNumberField("liveSlots", LiveSlots);
Report.SetNumberField("nullHoles", NullHoles);
Report.SetNumberField("longestContiguousHoleRun", LongestHoleRun);
Report.SetNumberField("sparsityPercent", SparsityPct);

UE_LOGFMT(LogAngelscript, Log, "GUObjectArray fragmentation: {} live, {} holes ({}% sparse), longest hole run {}.", LiveSlots, NullHoles, SparsityPct, LongestHoleRun);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
