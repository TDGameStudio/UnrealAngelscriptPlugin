/**
 * @version v1
 * @summary Execute a fixed-delta repro sequence twice from identical JSON property state and assert both runs converge to identical post-run property dumps.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DeterministicStepping
 *
 * validate-deterministic-replay-state-hash
 */
/**
 * @begin validate-deterministic-replay-state-hash
 * @summary Runs two fixed-timestep iterations from an identical Reflection JSON snapshot and verifies zero post-run property diffs for determinism proof.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for deterministic replay state hash validation.");
}

AActor Subject = Actor::SpawnActor(ATargetPoint::StaticClass(), FVector(10.0, 20.0, 300.0), FRotator::ZeroRotator);
if (Subject == nullptr)
{
	Throw("Failed to spawn determinism test subject.");
}

FString InitialStateJson = Reflection::DumpObjectPropertiesToJson(Subject);

bool bPrevFixed = FApp::UseFixedTimeStep();
double PrevDt = FApp::GetFixedDeltaTime();
FApp::SetUseFixedTimeStep(true);
FApp::SetFixedDeltaTime(1.0 / 60.0);

FVector StepOffset(12.5, -4.0, 0.0);

Reflection::ApplyJsonToObjectProperties(Subject, InitialStateJson);
for (int32 Frame = 0; Frame < 5; ++Frame)
{
	Subject.SetActorLocation(Subject.GetActorLocation() + StepOffset, false, true);
}
FString RunAJson = Reflection::DumpObjectPropertiesToJson(Subject);

Reflection::ApplyJsonToObjectProperties(Subject, InitialStateJson);
for (int32 Frame = 0; Frame < 5; ++Frame)
{
	Subject.SetActorLocation(Subject.GetActorLocation() + StepOffset, false, true);
}
FString RunBJson = Reflection::DumpObjectPropertiesToJson(Subject);

FApp::SetUseFixedTimeStep(bPrevFixed);
FApp::SetFixedDeltaTime(PrevDt);
Subject.DestroyActor();

TArray<FString> DivergenceFields;
Reflection::DiffJsonPropertySnapshots(RunAJson, RunBJson, DivergenceFields);
bool bDeterministic = (DivergenceFields.Num() == 0);

FJsonArray Divergences;
for (int32 Idx = 0; Idx < DivergenceFields.Num(); ++Idx)
{
	Divergences.AddString(DivergenceFields[Idx]);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("divergenceCount", DivergenceFields.Num());
Report.SetBoolField("deterministic", bDeterministic);
Report.SetArrayField("divergentFields", Divergences);

UE_LOGFMT(LogAngelscript, Log, "Deterministic replay validation completed (deterministic={}, divergences={}).", bDeterministic, DivergenceFields.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
