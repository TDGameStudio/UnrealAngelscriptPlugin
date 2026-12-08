/**
 * @version v1
 * @summary Detects component mobility mismatches where a Static child USceneComponent is attached beneath a Movable or Stationary parent.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-actor-root-mobility-mismatch
 */
/**
 * @begin check-actor-root-mobility-mismatch
 * @summary Compares each child USceneComponent Mobility enum against its attach parent Mobility to flag invalid static-under-movable hierarchies.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 CheckedAttachments = 0;
FJsonArray Mismatches;

for (int32 ActorIndex = 0; ActorIndex < AllActors.Num(); ++ActorIndex)
{
	AActor Actor = AllActors[ActorIndex];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USceneComponent> SceneComps;
	Actor.GetComponentsByClass(SceneComps);
	for (int32 CompIndex = 0; CompIndex < SceneComps.Num(); ++CompIndex)
	{
		USceneComponent Child = SceneComps[CompIndex];
		if (Child == nullptr || Child.IsVisualizationComponent())
		{
			continue;
		}

		USceneComponent Parent = Child.GetAttachParent();
		if (Parent == nullptr)
		{
			continue;
		}

		CheckedAttachments += 1;
		EComponentMobility ParentMob = Parent.Mobility;
		EComponentMobility ChildMob = Child.Mobility;

		bool bInvalidStaticChild = (ParentMob == EComponentMobility::Movable && ChildMob != EComponentMobility::Movable)
			|| (ParentMob == EComponentMobility::Stationary && ChildMob == EComponentMobility::Static);

		if (bInvalidStaticChild)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("childComponent", FString::Format("{}", Child.GetName()));
			Item.SetStringField("parentComponent", FString::Format("{}", Parent.GetName()));
			Item.SetStringField("childMobility", ChildMob == EComponentMobility::Static ? "Static" : (ChildMob == EComponentMobility::Stationary ? "Stationary" : "Movable"));
			Item.SetStringField("parentMobility", ParentMob == EComponentMobility::Static ? "Static" : (ParentMob == EComponentMobility::Stationary ? "Stationary" : "Movable"));
			Mismatches.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("checkedAttachments", CheckedAttachments);
Report.SetNumberField("mismatchCount", Mismatches.Num());
Report.SetArrayField("mismatches", Mismatches);

UE_LOGFMT(LogAngelscript, Log, "Checked {} component attachments and found {} mobility mismatches.", CheckedAttachments, Mismatches.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
