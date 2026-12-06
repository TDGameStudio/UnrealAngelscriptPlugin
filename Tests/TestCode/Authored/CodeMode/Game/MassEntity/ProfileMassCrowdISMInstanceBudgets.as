/**
 * @version v1
 * @summary Audits UMassRepresentationSubsystem InstancedStaticMeshComponent batches for oversized instance counts and excessive draw-call fanout.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MassCrowd
 *
 * profile-mass-crowd-ism-instance-budgets
 */
/**
 * @begin profile-mass-crowd-ism-instance-budgets
 * @summary Inspects Mass visualization ISM components for per-batch instance counts, custom data float width, and material slot count.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Mass crowd ISM budget audit.");
}

UMassRepresentationSubsystem RepSubsystem = MassCrowdDebug::GetRepresentationSubsystem(World);
if (RepSubsystem == nullptr)
{
	Throw("UMassRepresentationSubsystem is not active in the current world.");
}

TArray<FMassISMBatchAuditInfo> Batches;
MassCrowdDebug::GetISMBatchAuditInfos(RepSubsystem, Batches);

const int32 MaxInstancesPerBatch = 4096;
const int32 MaxCustomDataFloats = 16;

int32 TotalInstances = 0;
FJsonArray OverBudgetBatches;

for (int32 Index = 0; Index < Batches.Num(); ++Index)
{
	FMassISMBatchAuditInfo Batch = Batches[Index];
	TotalInstances += Batch.InstanceCount;

	if (Batch.InstanceCount > MaxInstancesPerBatch || Batch.NumCustomDataFloats > MaxCustomDataFloats || Batch.MaterialSlotCount > 4)
	{
		FJsonObject Item;
		Item.SetStringField("meshName", Batch.StaticMeshName);
		Item.SetNumberField("instanceCount", Batch.InstanceCount);
		Item.SetNumberField("customDataFloats", Batch.NumCustomDataFloats);
		Item.SetNumberField("materialSlots", Batch.MaterialSlotCount);
		Item.SetBoolField("castsDynamicShadow", Batch.bCastDynamicShadow);
		OverBudgetBatches.AddObject(Item);
		Warning(f"Mass ISM batch {Batch.StaticMeshName} exceeds budget: instances={Batch.InstanceCount}, customFloats={Batch.NumCustomDataFloats}.");
	}
}

FJsonObject Report;
Report.SetNumberField("ismBatchCount", Batches.Num());
Report.SetNumberField("totalInstances", TotalInstances);
Report.SetNumberField("overBudgetBatchCount", OverBudgetBatches.Num());
Report.SetArrayField("overBudgetBatches", OverBudgetBatches);

Log(f"Mass ISM audit: {Batches.Num()} batches, {TotalInstances} instances, {OverBudgetBatches.Num()} over budget.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
