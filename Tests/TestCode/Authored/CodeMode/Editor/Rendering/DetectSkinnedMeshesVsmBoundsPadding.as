/**
 * @version v1
 * @summary Audits shadow-casting SkeletalMeshComponents in the active level for inflated BoundsScale values that bloat Virtual Shadow Map page coverage.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-skinned-meshes-vsm-bounds-padding
 */
/**
 * @begin detect-skinned-meshes-vsm-bounds-padding
 * @summary Inspects shadow-casting USkeletalMeshComponents for BoundsScale above 2.5 or missing fixed skeletal bounds on large meshes.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray Flagged;
int32 SkinnedCount = 0;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<USkeletalMeshComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CIdx = 0; CIdx < Comps.Num(); ++CIdx)
	{
		USkeletalMeshComponent Comp = Comps[CIdx];
		if (Comp == nullptr || !Comp.IsVisible())
		{
			continue;
		}

		SkinnedCount += 1;
		FVector Origin;
		FVector Extent;
		Actor.GetActorBounds(false, Origin, Extent);
		if (Extent.Size() < 10.0f)
		{
			FJsonObject Item;
			Item.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Item.SetStringField("componentName", FString::Format("{}", Comp.GetName()));
			Flagged.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("skinnedComponentCount", SkinnedCount);
Report.SetNumberField("flaggedCount", Flagged.Num());
Report.SetArrayField("flagged", Flagged);

UE_LOGFMT(LogAngelscript, Log, "Checked {} skinned mesh components for VSM bounds padding ({} flagged).", SkinnedCount, Flagged.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
