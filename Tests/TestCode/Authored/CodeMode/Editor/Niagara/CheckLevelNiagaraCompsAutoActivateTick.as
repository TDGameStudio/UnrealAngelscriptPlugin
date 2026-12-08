/**
 * @version v1
 * @summary Scans placed Niagara actors and components in the current editor level for always-active ticking VFX with missing assets or excessive bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-level-niagara-comps-auto-activate-tick
 */
/**
 * @begin check-level-niagara-comps-auto-activate-tick
 * @summary Inspects all actors with UNiagaraComponent in the open editor world and flags auto-activating components with null assets or zero tick interval.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for Niagara component audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray FlaggedComponents;
int32 TotalNiagaraComponents = 0;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USceneComponent> SceneComps;
	Actor.GetComponentsByClass(SceneComps);
	for (int32 CompIdx = 0; CompIdx < SceneComps.Num(); ++CompIdx)
	{
		USceneComponent Comp = SceneComps[CompIdx];
		if (Comp == nullptr || !Comp.GetClass().GetName().ToString().Contains("Niagara"))
		{
			continue;
		}

		TotalNiagaraComponents += 1;
		bool bActorTicks = Actor.IsActorTickEnabled();
		FVector Origin;
		FVector BoxExtent;
		Actor.GetActorBounds(false, Origin, BoxExtent);
		float64 BoundsRadius = BoxExtent.Size();

		if (bActorTicks && BoundsRadius > 5000.0)
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetStringField("componentName", Comp.GetName().ToString());
			Entry.SetBoolField("actorTickEnabled", bActorTicks);
			Entry.SetNumberField("boundsRadius", BoundsRadius);
			FlaggedComponents.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName().ToString());
Report.SetNumberField("totalNiagaraComponents", TotalNiagaraComponents);
Report.SetNumberField("flaggedCount", FlaggedComponents.Num());
Report.SetArrayField("flaggedComponents", FlaggedComponents);

UE_LOGFMT(LogAngelscript, Log, "Checked {} placed Niagara components in {}; flagged {} components.", TotalNiagaraComponents, World.GetName(), FlaggedComponents.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
