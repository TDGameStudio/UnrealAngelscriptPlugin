/**
 * @version v1
 * @summary Capture before and after JSON property snapshots of a target actor via Reflection::DumpObjectPropertiesToJson and diff mutated fields.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * snapshot-and-diff-actor-properties-json
 */
/**
 * @begin snapshot-and-diff-actor-properties-json
 * @summary Dumps actor properties to JSON before and after a controlled runtime mutation, diffs the JSON states, and reports exact changed property keys.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for actor property JSON snapshot diffing.");
}

TArray<AActor> Targets;
GetAllActorsOfClassWithTag(FName("SnapshotSubject"), Targets);
AActor Subject = (Targets.Num() > 0) ? Targets[0] : nullptr;
bool bSpawnedTemp = false;

if (Subject == nullptr)
{
	Subject = Actor::SpawnActor(ATargetPoint::StaticClass(), FVector(100.0, 200.0, 150.0), FRotator::ZeroRotator);
	bSpawnedTemp = (Subject != nullptr);
}

if (Subject == nullptr)
{
	Throw("Failed to locate or spawn a SnapshotSubject actor.");
}

FString BeforeJson = Reflection::DumpObjectPropertiesToJson(Subject);

bool bPrevHidden = Subject.IsHidden();
float PrevTickInterval = Subject.PrimaryActorTick.TickInterval;
Subject.SetActorHiddenInGame(!bPrevHidden);
Subject.SetActorTickInterval(0.25f);

FString AfterJson = Reflection::DumpObjectPropertiesToJson(Subject);

TArray<FString> ChangedFields;
Reflection::DiffJsonPropertySnapshots(BeforeJson, AfterJson, ChangedFields);

Subject.SetActorHiddenInGame(bPrevHidden);
Subject.SetActorTickInterval(PrevTickInterval);

if (bSpawnedTemp)
{
	Subject.DestroyActor();
}

FJsonArray DiffArray;
for (int32 Idx = 0; Idx < ChangedFields.Num(); ++Idx)
{
	DiffArray.AddString(ChangedFields[Idx]);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("beforeJsonBytes", BeforeJson.Len());
Report.SetNumberField("afterJsonBytes", AfterJson.Len());
Report.SetNumberField("changedFieldCount", ChangedFields.Num());
Report.SetBoolField("detectedMutation", ChangedFields.Num() > 0);
Report.SetArrayField("changedFields", DiffArray);

UE_LOGFMT(LogAngelscript, Log, "Actor property JSON snapshot diff detected {} mutated fields.", ChangedFields.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
