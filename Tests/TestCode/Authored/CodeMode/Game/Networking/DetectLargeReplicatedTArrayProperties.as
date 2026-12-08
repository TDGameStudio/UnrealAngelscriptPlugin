/**
 * @version v1
 * @summary Detect large replicated raw TArray properties that should migrate to FFastArraySerializer to avoid O(N) delta spikes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-large-replicated-tarray-properties
 */
/**
 * @begin detect-large-replicated-tarray-properties
 * @summary Walk replicated actor and component FArrayProperty instances to flag raw TArrays exceeding element or byte budget thresholds.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for large replicated TArray audit.");
}

const int32 MaxRecommendedElements = 32;
const int32 MaxRecommendedBytes = 1024;
TArray<FReplicatedArrayPropertyStat> ArrayProps = NetDebug::ScanReplicatedRawArrays(World);

int32 OverElementBudget = 0;
int32 OverByteBudget = 0;
FJsonArray OversizedArrays;

for (int32 AIdx = 0; AIdx < ArrayProps.Num(); ++AIdx)
{
	FReplicatedArrayPropertyStat Prop = ArrayProps[AIdx];
	bool bTooManyElements = Prop.ElementCount >= MaxRecommendedElements;
	bool bTooManyBytes = Prop.EstimatedSerializedBytes >= MaxRecommendedBytes;

	if (bTooManyElements)
	{
		OverElementBudget += 1;
	}
	if (bTooManyBytes)
	{
		OverByteBudget += 1;
	}

	if (bTooManyElements || bTooManyBytes)
	{
		FJsonObject Item;
		Item.SetStringField("ownerObject", Prop.OwnerObjectName);
		Item.SetStringField("ownerClass", Prop.OwnerClassName);
		Item.SetStringField("propertyName", Prop.PropertyName);
		Item.SetStringField("innerElementType", Prop.InnerTypeName);
		Item.SetNumberField("elementCount", Prop.ElementCount);
		Item.SetNumberField("estimatedBytes", Prop.EstimatedSerializedBytes);
		OversizedArrays.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("scannedRawReplicatedArrays", ArrayProps.Num());
Report.SetNumberField("overElementBudgetCount", OverElementBudget);
Report.SetNumberField("overByteBudgetCount", OverByteBudget);
Report.SetArrayField("migrationCandidates", OversizedArrays);

UE_LOGFMT(LogAngelscript, Log, "Raw replicated TArrays: {} scanned, {} exceed budget and should consider FFastArraySerializer.", ArrayProps.Num(), OversizedArrays.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
