/**
 * @version v1
 * @summary Scans placed Niagara actors and components in the current editor level for always-active ticking VFX with missing assets or excessive bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-level-niagara-components-auto-activate-and-tick
 */
/**
 * @begin audit-level-niagara-components-auto-activate-and-tick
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

	TArray<UNiagaraComponent> NiagaraComps;
	Actor.GetComponentsByClass(NiagaraComps);
	for (int32 CompIdx = 0; CompIdx < NiagaraComps.Num(); ++CompIdx)
	{
		UNiagaraComponent Comp = NiagaraComps[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		TotalNiagaraComponents += 1;
		bool bNullAsset = Comp.GetAsset() == nullptr;
		bool bAutoActivate = Comp.bAutoActivate;
		float32 BoundsRadius = Comp.GetBoundsRadius();

		if (bNullAsset || (bAutoActivate && BoundsRadius > 5000.0f))
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetStringField("componentName", Comp.GetName());
			Entry.SetBoolField("missingNiagaraAsset", bNullAsset);
			Entry.SetBoolField("autoActivate", bAutoActivate);
			Entry.SetNumberField("boundsRadius", BoundsRadius);
			FlaggedComponents.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName());
Report.SetNumberField("totalNiagaraComponents", TotalNiagaraComponents);
Report.SetNumberField("flaggedCount", FlaggedComponents.Num());
Report.SetArrayField("flaggedComponents", FlaggedComponents);

Log(f"Audited {TotalNiagaraComponents} placed Niagara components in {World.GetName()}; flagged {FlaggedComponents.Num()} components.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
