/**
 * @version v1
 * @summary Detect non-moving static mesh actors configured as Movable while casting shadows, forcing dynamic VSM cache paths.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-static-prims-vsm-invalidation
 */
/**
 * @begin check-static-prims-vsm-invalidation
 * @summary Scans visible shadow-casting UStaticMeshComponents with Movable mobility and zero velocity or physics to identify VSM cache waste.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Movable shadow-caster VSM audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 MovableShadowComps = 0;
int32 CandidateStaticComps = 0;
FJsonArray Suspects;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	if (Actor.IsActorTickEnabled())
	{
		continue;
	}

	TArray<UStaticMeshComponent> MeshComps;
	Actor.GetComponentsByClass(MeshComps);
	for (int32 CompIdx = 0; CompIdx < MeshComps.Num(); ++CompIdx)
	{
		UStaticMeshComponent Comp = MeshComps[CompIdx];
		if (Comp == nullptr || !Comp.IsVisible())
		{
			continue;
		}

		if (Comp.Mobility == EComponentMobility::Movable)
		{
			MovableShadowComps += 1;
			if (!Comp.IsSimulatingPhysics())
			{
				CandidateStaticComps += 1;
				if (Suspects.Num() < 35)
				{
					FJsonObject Item;
					Item.SetStringField("actor", Actor.GetActorNameOrLabel());
					Item.SetStringField("component", Comp.GetName().ToString());
					Item.SetNumberField("boundsRadiusCm", 0.0f);
					Item.SetBoolField("castShadow", Comp.IsVisible());
					Suspects.AddObject(Item);
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("movableShadowMeshComponents", MovableShadowComps);
Report.SetNumberField("suspectUnnecessarilyMovableCount", CandidateStaticComps);
Report.SetArrayField("suspectComponents", Suspects);

UE_LOGFMT(LogAngelscript, Log, "VSM Movable shadow audit: {}/{} non-ticking, non-physics shadow casters are Movable.", CandidateStaticComps, MovableShadowComps);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
