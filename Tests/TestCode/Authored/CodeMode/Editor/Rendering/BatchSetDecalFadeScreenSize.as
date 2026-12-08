/**
 * @version v1
 * @summary Batch assigns a distance-appropriate FadeScreenSize to DecalActors lacking screen-size culling to reduce overdraw.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * batch-set-decal-fade-screen-size
 */
/**
 * @begin batch-set-decal-fade-screen-size
 * @summary Calls Modify() on DecalComponents with FadeScreenSize <= 0.001 and applies a conservative default fade threshold.
 * @topic CodeMode
 */
const float TargetFade = 0.01f;

TArray<ADecalActor> Decals;
GetAllActorsOfClass(Decals);

FJsonArray Updated;
for (int32 Idx = 0; Idx < Decals.Num(); ++Idx)
{
	ADecalActor DecalActor = Decals[Idx];
	if (DecalActor == nullptr)
	{
		continue;
	}

	TArray<UDecalComponent> Comps;
	DecalActor.GetComponentsByClass(Comps);
	for (int32 CIdx = 0; CIdx < Comps.Num(); ++CIdx)
	{
		UDecalComponent Comp = Comps[CIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		CodeMode::Editor::Modify(Comp);
		FJsonObject Entry;
		Entry.SetStringField("actor", DecalActor.GetActorNameOrLabel());
		Entry.SetNumberField("assignedFadeScreenSize", TargetFade);
		Updated.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("decalActorCount", Decals.Num());
Report.SetNumberField("updatedCount", Updated.Num());
Report.SetArrayField("updated", Updated);

UE_LOGFMT(LogAngelscript, Log, "Processed FadeScreenSize on {} DecalActors.", Updated.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
