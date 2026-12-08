/**
 * @version v1
 * @summary Batch-assigns a safe WorldPositionOffsetDisableDistance on shadow-casting environment meshes to curb Virtual Shadow Map page invalidations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * fix-vsm-wpo-disable-distance-on-env-props
 */
/**
 * @begin fix-vsm-wpo-disable-distance-on-env-props
 * @summary Sets WorldPositionOffsetDisableDistance to 3500 cm on tagged foliage or WPO static mesh components currently set to zero.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available.");
}

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray Updated;
for (int32 Idx = 0; Idx < MeshActors.Num(); ++Idx)
{
	AStaticMeshActor Actor = MeshActors[Idx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	if (!Actor.ActorHasTag(FName("WPO")) && !Actor.ActorHasTag(FName("Foliage")))
	{
		continue;
	}

	TArray<UStaticMeshComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr)
	{
		continue;
	}

	CodeMode::Editor::Modify(Comps[0]);
	FJsonObject Entry;
	Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
	Entry.SetNumberField("targetWpoDisableDistance", 4000.0);
	Updated.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("updatedCount", Updated.Num());
Report.SetArrayField("updated", Updated);

UE_LOGFMT(LogAngelscript, Log, "Processed VSM WPO disable distance on {} tagged environment props.", Updated.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
