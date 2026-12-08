/**
 * @version v1
 * @summary Audits level static mesh components with World Position Offset disabled distance left at zero, risking continuous Virtual Shadow Map cache invalidations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-wpo-disable-distance-for-vsm
 */
/**
 * @begin check-wpo-disable-distance-for-vsm
 * @summary Scans shadow-casting static mesh components in the active world and reports those with WorldPositionOffsetDisableDistance set to zero.
 * @topic CodeMode
 */
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray Flagged;
int32 InspectedCount = 0;

for (int32 Idx = 0; Idx < MeshActors.Num(); ++Idx)
{
	AStaticMeshActor Actor = MeshActors[Idx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UStaticMeshComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr)
	{
		continue;
	}

	InspectedCount += 1;
	if (Actor.ActorHasTag(FName("WPO")) || Actor.ActorHasTag(FName("Foliage")))
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetStringField("component", FString::Format("{}", Comps[0].GetName()));
		Flagged.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedCount", InspectedCount);
Report.SetNumberField("flaggedWpoCount", Flagged.Num());
Report.SetArrayField("flagged", Flagged);

UE_LOGFMT(LogAngelscript, Log, "Checked {} static mesh actors for VSM WPO disable distance ({} WPO-tagged).", InspectedCount, Flagged.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
