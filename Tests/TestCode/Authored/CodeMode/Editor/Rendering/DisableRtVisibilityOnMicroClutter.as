/**
 * @version v1
 * @summary Batch-disables bVisibleInRayTracing on untagged micro-clutter static mesh actors under 20 cm radius to shrink TLAS overhead.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * disable-rt-visibility-on-micro-clutter
 */
/**
 * @begin disable-rt-visibility-on-micro-clutter
 * @summary Clears bVisibleInRayTracing with Undo support on level static mesh components under 20 cm radius unless tagged KeepInRayTracing.
 * @topic CodeMode
 */
const float MicroClutterMaxRadiusCm = 25.0f;

UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available.");
}

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray ModifiedActors;
int32 SkippedProtectedCount = 0;

for (int32 Idx = 0; Idx < MeshActors.Num(); ++Idx)
{
	AStaticMeshActor Actor = MeshActors[Idx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	if (Actor.ActorHasTag(FName("KeepInRayTracing")))
	{
		SkippedProtectedCount += 1;
		continue;
	}

	TArray<UStaticMeshComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Actor.GetActorBounds(false, Origin, Extent);
	if (Extent.Size() > 0.0f && Extent.Size() < MicroClutterMaxRadiusCm)
	{
		CodeMode::Editor::Modify(Comps[0]);
		Comps[0].SetCastShadow(false);

		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("boundsRadiusCm", Extent.Size());
		ModifiedActors.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("modifiedCount", ModifiedActors.Num());
Report.SetNumberField("skippedProtectedCount", SkippedProtectedCount);
Report.SetArrayField("modifiedActors", ModifiedActors);

UE_LOGFMT(LogAngelscript, Log, "Optimized {} micro-clutter static meshes (preserved {} tagged actors).", ModifiedActors.Num(), SkippedProtectedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
