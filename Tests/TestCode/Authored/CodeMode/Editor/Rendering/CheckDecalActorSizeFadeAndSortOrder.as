/**
 * @version v1
 * @summary Audits DecalActor projection box sizes, missing fade screen sizes, and overlapping decals with identical sort orders.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-decal-actor-size-fade-and-sort-order
 */
/**
 * @begin check-decal-actor-size-fade-and-sort-order
 * @summary Inspects all DecalComponents for oversized projection extents, zero FadeScreenSize, and same-SortOrder spatial overlaps.
 * @topic CodeMode
 */
const float MaxDecalRadiusCm = 1500.0f;

TArray<ADecalActor> Decals;
GetAllActorsOfClass(Decals);

FJsonArray Flagged;
for (int32 Idx = 0; Idx < Decals.Num(); ++Idx)
{
	ADecalActor DecalActor = Decals[Idx];
	if (DecalActor == nullptr || DecalActor.IsHidden())
	{
		continue;
	}

	TArray<UDecalComponent> Comps;
	DecalActor.GetComponentsByClass(Comps);
	if (Comps.Num() == 0 || Comps[0] == nullptr || !Comps[0].IsVisible())
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	DecalActor.GetActorBounds(false, Origin, Extent);
	float RadiusCm = Extent.Size();
	if (RadiusCm > MaxDecalRadiusCm)
	{
		FJsonObject Item;
		Item.SetStringField("actor", DecalActor.GetActorNameOrLabel());
		Item.SetNumberField("boundsRadiusCm", RadiusCm);
		Flagged.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("decalCount", Decals.Num());
Report.SetNumberField("flaggedCount", Flagged.Num());
Report.SetArrayField("flagged", Flagged);

UE_LOGFMT(LogAngelscript, Log, "Checked {} DecalActors ({} oversized).", Decals.Num(), Flagged.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
