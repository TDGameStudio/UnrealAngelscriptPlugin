/**
 * @version v1
 * @summary Detects static mesh components attached under movable parent components that break Lightmass baking.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-static-lighting-mobility-on-movable-blueprints
 */
/**
 * @begin audit-static-lighting-mobility-on-movable-blueprints
 * @summary Walks scene component hierarchies across all level actors to find Static children parented beneath Movable or Stationary ancestors.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 ScannedComponents = 0;
int32 MobilityMismatchCount = 0;
FJsonArray Mismatches;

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
		if (Comp == nullptr)
		{
			continue;
		}
		ScannedComponents += 1;

		USceneComponent Parent = Comp.GetAttachParent();
		if (Parent == nullptr)
		{
			continue;
		}

		bool bChildMoreStatic = (Comp.Mobility == EComponentMobility::Static && Parent.Mobility != EComponentMobility::Static)
			|| (Comp.Mobility == EComponentMobility::Stationary && Parent.Mobility == EComponentMobility::Movable);

		if (bChildMoreStatic)
		{
			MobilityMismatchCount += 1;
			if (Mismatches.Num() < 40)
			{
				FJsonObject Entry;
				Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
				Entry.SetStringField("component", Comp.GetName());
				Entry.SetStringField("parentComponent", Parent.GetName());
				Mismatches.AddObject(Entry);
			}
		}
	}
}

if (MobilityMismatchCount > 0)
{
	Warning(f"Detected {MobilityMismatchCount} component mobility hierarchy mismatches across {ScannedComponents} components.");
}
else
{
	Log(f"Zero component mobility hierarchy mismatches across {ScannedComponents} scene components.");
}

FJsonObject Report;
Report.SetNumberField("scannedComponents", ScannedComponents);
Report.SetNumberField("mobilityMismatchCount", MobilityMismatchCount);
Report.SetArrayField("mismatches", Mismatches);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
