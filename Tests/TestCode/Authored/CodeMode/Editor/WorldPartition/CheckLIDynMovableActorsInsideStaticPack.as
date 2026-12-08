/**
 * @version v1
 * @summary Inspects source actors inside ALevelInstance sublevels targeted for packing to flag Movable, light, or ticking gameplay actors that cannot pack into ISMs.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-li-dyn-movable-actors-inside-static-pack
 */
/**
 * @begin check-li-dyn-movable-actors-inside-static-pack
 * @summary Iterates loaded sublevel actors via ULevelInstanceSubsystem::ForEachActorInLevelInstance and reports Movable or dynamic actors blocking static ISM packing.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for LevelInstance packability audit.");
}

ULevelInstanceSubsystem Subsystem = ULevelInstanceSubsystem::Get(World);
if (Subsystem == nullptr)
{
	Throw("ULevelInstanceSubsystem is unavailable in the active world.");
}

TArray<ALevelInstance> LevelInstances;
GetAllActorsOfClass(LevelInstances);

int32 AuditedInstances = 0;
int32 UnpackableActorCount = 0;
FJsonArray UnpackableEntries;

for (int32 Index = 0; Index < LevelInstances.Num(); ++Index)
{
	ALevelInstance Instance = LevelInstances[Index];
	if (Instance == nullptr || !Subsystem.IsLoaded(Instance))
	{
		continue;
	}

	AuditedInstances += 1;
	TArray<AActor> SubActors;
	Subsystem.GetActorsInLevelInstance(Instance, SubActors);

	int32 MovableCount = 0;
	int32 TickingCount = 0;
	int32 NonStaticMeshCount = 0;

	for (int32 SubIdx = 0; SubIdx < SubActors.Num(); ++SubIdx)
	{
		AActor SubActor = SubActors[SubIdx];
		if (SubActor == nullptr)
		{
			continue;
		}

		USceneComponent RootComp = SubActor.GetRootComponent();
		bool bIsMovable = RootComp != nullptr && RootComp.Mobility == EComponentMobility::Movable;
		bool bTicks = SubActor.IsActorTickEnabled();
		bool bIsStaticMeshActor = Cast<AStaticMeshActor>(SubActor) != nullptr;

		if (bIsMovable)
		{
			MovableCount += 1;
		}
		if (bTicks)
		{
			TickingCount += 1;
		}
		if (!bIsStaticMeshActor)
		{
			NonStaticMeshCount += 1;
		}
	}

	int32 Blockers = MovableCount + TickingCount;
	if (Blockers > 0)
	{
		UnpackableActorCount += Blockers;
		UE_LOGFMT(LogAngelscript, Warning, "LevelInstance {} contains {} Movable and {} ticking actors unsuitable for static packing.", Instance.GetActorNameOrLabel(), MovableCount, TickingCount);

		FJsonObject Entry;
		Entry.SetStringField("levelInstance", Instance.GetActorNameOrLabel());
		Entry.SetNumberField("subActorCount", SubActors.Num());
		Entry.SetNumberField("movableActorCount", MovableCount);
		Entry.SetNumberField("tickingActorCount", TickingCount);
		Entry.SetNumberField("nonStaticMeshActorCount", NonStaticMeshCount);
		UnpackableEntries.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedLoadedInstances", AuditedInstances);
Report.SetNumberField("totalUnpackableBlockers", UnpackableActorCount);
Report.SetArrayField("instancesWithBlockers", UnpackableEntries);

UE_LOGFMT(LogAngelscript, Log, "Audited {} loaded LevelInstances for static ISM packability; found {} with dynamic/movable blockers.", AuditedInstances, UnpackableEntries.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
