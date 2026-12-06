/**
 * @version v1
 * @summary Detect static mesh actors whose actor tick or static mesh component tick was accidentally left enabled at runtime.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-tick-enabled-static-mesh-actors
 */
/**
 * @begin audit-tick-enabled-static-mesh-actors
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
	UStaticMeshComponent MeshComp = MeshActor.StaticMeshComponent;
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
			Item.SetNumberField("tickInterval", MeshActor.PrimaryActorTick.TickInterval);
			Offenders.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalStaticMeshActors", MeshActors.Num());
Report.SetNumberField("actorTickEnabledCount", ActorTickEnabledCount);
Report.SetNumberField("componentTickEnabledCount", ComponentTickEnabledCount);
Report.SetArrayField("offenders", Offenders);

Log(f"StaticMeshActor tick audit: {ActorTickEnabledCount} actor-ticking and {ComponentTickEnabledCount} component-ticking out of {MeshActors.Num()}.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
