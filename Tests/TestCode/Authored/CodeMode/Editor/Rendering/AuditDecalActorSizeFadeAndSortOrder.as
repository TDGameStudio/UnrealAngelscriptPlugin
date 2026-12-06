/**
 * @version v1
 * @summary Audits DecalActor projection box sizes, missing fade screen sizes, and overlapping decals with identical sort orders.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-decal-actor-size-fade-and-sort-order
 */
/**
 * @begin audit-decal-actor-size-fade-and-sort-order
 * @summary Inspects all DecalComponents for oversized projection extents, zero FadeScreenSize, and same-SortOrder spatial overlaps.
 * @topic CodeMode
 */
const float MaxDecalExtentCm = 2000.0;
const float MinFadeScreenSize = 0.005;

TArray<ADecalActor> Decals;
GetAllActorsOfClass(Decals);

int32 OversizedCount = 0;
int32 ZeroFadeCount = 0;
TArray<FString> Labels;
TArray<FVector> Origins;
TArray<FVector> Extents;
TArray<int32> SortOrders;
FJsonArray DecalIssues;

for (int32 Index = 0; Index < Decals.Num(); ++Index)
{
	ADecalActor DecalActor = Decals[Index];
	if (DecalActor == nullptr || DecalActor.IsHidden())
	{
		continue;
	}

	TArray<UDecalComponent> Comps;
	DecalActor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		UDecalComponent Comp = Comps[CompIdx];
		if (Comp == nullptr || !Comp.IsVisible())
		{
			continue;
		}

		FVector Origin;
		FVector Extent;
		DecalActor.GetActorBounds(false, Origin, Extent);

		bool bOversized = Extent.X > MaxDecalExtentCm || Extent.Y > MaxDecalExtentCm || Extent.Z > MaxDecalExtentCm;
		bool bNoFade = Comp.FadeScreenSize < MinFadeScreenSize;

		if (bOversized)
		{
			OversizedCount += 1;
		}
		if (bNoFade)
		{
			ZeroFadeCount += 1;
		}

		if (bOversized || bNoFade)
		{
			FJsonObject Item;
			Item.SetStringField("actor", DecalActor.GetActorNameOrLabel());
			Item.SetBoolField("oversizedProjection", bOversized);
			Item.SetBoolField("missingFadeScreenSize", bNoFade);
			Item.SetNumberField("fadeScreenSize", Comp.FadeScreenSize);
			Item.SetNumberField("sortOrder", Comp.SortOrder);
			DecalIssues.AddObject(Item);
		}

		Labels.Add(DecalActor.GetActorNameOrLabel());
		Origins.Add(Origin);
		Extents.Add(Extent);
		SortOrders.Add(Comp.SortOrder);
	}
}

int32 SortConflictPairs = 0;
FJsonArray SortConflicts;
for (int32 Left = 0; Left < Labels.Num(); ++Left)
{
	for (int32 Right = Left + 1; Right < Labels.Num(); ++Right)
	{
		if (SortOrders[Left] != SortOrders[Right])
		{
			continue;
		}

		FVector Delta = Origins[Left] - Origins[Right];
		bool bOverlaps =
			Math::Abs(Delta.X) < (Extents[Left].X + Extents[Right].X) &&
			Math::Abs(Delta.Y) < (Extents[Left].Y + Extents[Right].Y) &&
			Math::Abs(Delta.Z) < (Extents[Left].Z + Extents[Right].Z);

		if (bOverlaps)
		{
			SortConflictPairs += 1;
			FJsonObject Pair;
			Pair.SetStringField("first", Labels[Left]);
			Pair.SetStringField("second", Labels[Right]);
			Pair.SetNumberField("sortOrder", SortOrders[Left]);
			SortConflicts.AddObject(Pair);
		}
	}
}

Log(f"Audited {Labels.Num()} active decals: oversized={OversizedCount}, noFade={ZeroFadeCount}, sortConflicts={SortConflictPairs}.");

FJsonObject Report;
Report.SetNumberField("activeDecalCount", Labels.Num());
Report.SetNumberField("oversizedCount", OversizedCount);
Report.SetNumberField("zeroFadeCount", ZeroFadeCount);
Report.SetNumberField("sortConflictPairCount", SortConflictPairs);
Report.SetArrayField("decalIssues", DecalIssues);
Report.SetArrayField("sortConflicts", SortConflicts);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
