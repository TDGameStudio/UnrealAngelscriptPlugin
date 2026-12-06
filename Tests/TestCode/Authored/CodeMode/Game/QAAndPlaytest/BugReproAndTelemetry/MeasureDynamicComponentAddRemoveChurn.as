/**
 * @version v1
 * @summary Repeatedly create, attach, and destroy runtime USceneComponent instances on a temporary harness actor to detect component registration leaks.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:SoakStress
 *
 * measure-dynamic-component-add-remove-churn
 */
/**
 * @begin measure-dynamic-component-add-remove-churn
 * @summary Cycles dynamic USceneComponent creation and DestroyComponent on a spawned harness actor and asserts final component count returns to baseline.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dynamic component churn measurement.");
}

AActor Harness = Actor::SpawnActor(ATargetPoint::StaticClass(), FVector(0.0, 0.0, 100.0), FRotator::ZeroRotator);
if (Harness == nullptr)
{
	Throw("Failed to spawn harness actor for dynamic component churn.");
}

TArray<USceneComponent> BaselineComps;
Harness.GetComponentsByClass(BaselineComps);
int32 BaselineCount = BaselineComps.Num();

const int32 ChurnCycles = 25;
int32 CreatedCount = 0;
int32 DestroyedCount = 0;

for (int32 Idx = 0; Idx < ChurnCycles; ++Idx)
{
	USceneComponent TempComp = USceneComponent::Create(Harness, n"None");
	if (TempComp != nullptr)
	{
		CreatedCount += 1;
		TempComp.AttachToComponent(Harness.GetRootComponent(), n"None", EAttachmentRule::KeepRelative);
		TempComp.SetRelativeLocation(FVector(double(Idx) * 5.0, 0.0, 0.0));
		TempComp.DestroyComponent(Harness);
		DestroyedCount += 1;
	}
}

TArray<USceneComponent> FinalComps;
Harness.GetComponentsByClass(FinalComps);
int32 FinalCount = FinalComps.Num();
int32 LeakedComponents = FinalCount - BaselineCount;

Harness.DestroyActor();

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("baselineComponents", BaselineCount);
Report.SetNumberField("createdComponents", CreatedCount);
Report.SetNumberField("destroyedComponents", DestroyedCount);
Report.SetNumberField("finalComponents", FinalCount);
Report.SetNumberField("leakedComponents", LeakedComponents);
Report.SetBoolField("passed", LeakedComponents <= 0);

Log(f"Dynamic component churn cycled {CreatedCount} components (baseline={BaselineCount}, final={FinalCount}, leaked={LeakedComponents}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
