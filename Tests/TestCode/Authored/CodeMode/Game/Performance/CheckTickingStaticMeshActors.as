/**
 * @version v1
 * @summary Detect static mesh actors whose actor tick or static mesh component tick was accidentally left enabled at runtime.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-ticking-static-mesh-actors
 */
/**
 * @begin check-ticking-static-mesh-actors
 * @summary Enumerates all AStaticMeshActor instances and flags any with enabled actor ticks or enabled UStaticMeshComponent ticks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for static mesh actor tick audit.");
}

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

int32 ActorTickEnabledCount = 0;
int32 ComponentTickEnabledCount = 0;
FJsonArray Offenders;

for (int32 Idx = 0; Idx < MeshActors.Num(); ++Idx)
{
	AStaticMeshActor MeshActor = MeshActors[Idx];
	if (MeshActor == nullptr)
	{
		continue;
	}

	bool bActorTick = MeshActor.IsActorTickEnabled();
	TArray<UStaticMeshComponent> SmComps;
	MeshActor.GetComponentsByClass(SmComps);
	UStaticMeshComponent MeshComp = SmComps.Num() > 0 ? SmComps[0] : nullptr;
	bool bCompTick = MeshComp != nullptr && MeshComp.IsComponentTickEnabled();

	if (bActorTick)
	{
		ActorTickEnabledCount += 1;
	}
	if (bCompTick)
	{
		ComponentTickEnabledCount += 1;
	}

	if (bActorTick || bCompTick)
	{
		if (Offenders.Num() < 50)
		{
			FJsonObject Item;
			Item.SetStringField("actor", MeshActor.GetActorNameOrLabel());
			Item.SetBoolField("actorTickEnabled", bActorTick);
			Item.SetBoolField("componentTickEnabled", bCompTick);
			Item.SetNumberField("tickInterval", (MeshActor.GetRootComponent() != nullptr ? MeshActor.GetRootComponent().GetComponentTickInterval() : 0.0f));
			Offenders.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("totalStaticMeshActors", MeshActors.Num());
Report.SetNumberField("actorTickEnabledCount", ActorTickEnabledCount);
Report.SetNumberField("componentTickEnabledCount", ComponentTickEnabledCount);
Report.SetArrayField("offenders", Offenders);

UE_LOGFMT(LogAngelscript, Log, "StaticMeshActor tick audit: {} actor-ticking and {} component-ticking out of {}.", ActorTickEnabledCount, ComponentTickEnabledCount, MeshActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
