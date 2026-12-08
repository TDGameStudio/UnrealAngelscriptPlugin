/**
 * @version v1
 * @summary Snapshot a repro actor to JSON, apply destructive state mutations, restore via Reflection::ApplyJsonToObjectProperties, and verify round-trip parity.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * restore-actor-state-from-json-snapshot
 */
/**
 * @begin restore-actor-state-from-json-snapshot
 * @summary Validates Reflection::DumpObjectPropertiesToJson and ApplyJsonToObjectProperties round-trip restoration on a live repro actor.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for actor JSON state restoration test.");
}

AActor ReproActor = Actor::SpawnActor(AStaticMeshActor::StaticClass(), FVector(50.0, 75.0, 125.0), FRotator(0.0, 15.0, 0.0));
if (ReproActor == nullptr)
{
	Throw("Failed to spawn AStaticMeshActor for JSON snapshot restoration test.");
}

ReproActor.SetActorTickInterval(0.1f);
ReproActor.SetActorHiddenInGame(false);
FString BaselineJson = Reflection::DumpObjectPropertiesToJson(ReproActor);

ReproActor.SetActorTickInterval(2.5f);
ReproActor.SetActorHiddenInGame(true);
ReproActor.SetActorScale3D(FVector(3.0, 3.0, 3.0));

bool bApplied = Reflection::ApplyJsonToObjectProperties(ReproActor, BaselineJson);
FString RestoredJson = Reflection::DumpObjectPropertiesToJson(ReproActor);

TArray<FString> RemainingDiffs;
Reflection::DiffJsonPropertySnapshots(BaselineJson, RestoredJson, RemainingDiffs);

ReproActor.DestroyActor();

bool bPassed = bApplied && (RemainingDiffs.Num() == 0);

FJsonArray ResidualArray;
for (int32 Idx = 0; Idx < RemainingDiffs.Num(); ++Idx)
{
	ResidualArray.AddString(RemainingDiffs[Idx]);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetBoolField("applySucceeded", bApplied);
Report.SetNumberField("residualDiffCount", RemainingDiffs.Num());
Report.SetBoolField("passed", bPassed);
Report.SetArrayField("residualDiffs", ResidualArray);

UE_LOGFMT(LogAngelscript, Log, "Actor JSON snapshot restore completed (applied={}, residualDiffs={}).", bApplied, RemainingDiffs.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
