/**
 * @version v1
 * @summary Measure FFastArraySerializer dirty-item churn rate per second to catch inventory or buff arrays marked dirty every tick.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-fast-array-dirty-item-churn-rate
 */
/**
 * @begin profile-fast-array-dirty-item-churn-rate
 * @summary Sample ArrayReplicationKey increments and MarkItemDirty deltas across live FFastArraySerializer properties.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for FFastArraySerializer churn audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Active UNetDriver is required to profile FastArray churn.");
}

const float32 HighChurnPerSec = 15.0f;
TArray<FFastArrayChurnSample> Samples = NetDebug::SampleFastArrayDirtyChurn(NetDriver, 3.0f);

int32 TotalDirtyMarks = 0;
FJsonArray ChurningArrays;

for (int32 Idx = 0; Idx < Samples.Num(); ++Idx)
{
	FFastArrayChurnSample S = Samples[Idx];
	TotalDirtyMarks += S.DirtyItemMarkCount;
	float32 MarksPerSec = S.SampleDurationSeconds > 0.0f
		? float32(S.DirtyItemMarkCount) / S.SampleDurationSeconds
		: 0.0f;

	if (MarksPerSec >= HighChurnPerSec)
	{
		FJsonObject Item;
		Item.SetStringField("ownerActor", S.OwnerActorName);
		Item.SetStringField("propertyName", S.PropertyName);
		Item.SetNumberField("itemCount", S.CurrentItemCount);
		Item.SetNumberField("dirtyMarksPerSec", MarksPerSec);
		Item.SetNumberField("arrayRepKeyDelta", S.ArrayReplicationKeyDelta);
		Item.SetNumberField("avgBytesPerDelta", S.AvgDeltaSerializedBytes);
		ChurningArrays.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedFastArrays", Samples.Num());
Report.SetNumberField("totalDirtyMarksInWindow", TotalDirtyMarks);
Report.SetArrayField("highChurnArrays", ChurningArrays);

UE_LOGFMT(LogAngelscript, Log, "FastArray dirty churn: {} arrays sampled, {} dirty marks, {} exceeding {}/sec.", Samples.Num(), TotalDirtyMarks, ChurningArrays.Num(), HighChurnPerSec);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
