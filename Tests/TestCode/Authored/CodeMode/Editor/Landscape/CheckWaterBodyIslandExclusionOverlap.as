/**
 * @version v1
 * @summary Audits WaterBodyIsland and WaterBodyExclusionVolume placement against owning ocean or lake bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:WaterSystem
 *
 * check-water-body-island-exclusion-overlap
 */
/**
 * @begin check-water-body-island-exclusion-overlap
 * @summary Verifies that WaterBodyIsland and WaterBodyExclusionVolume actors overlap an Ocean or Lake WaterBody and contain non-degenerate closed spline shapes.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TArray<FVector> BasinOrigins;
TArray<FVector> BasinExtents;
TArray<AActor> Modifiers;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}
	FString ClassName = Actor.GetClass().GetName();
	if (ClassName.Contains("WaterBodyOcean") || ClassName.Contains("WaterBodyLake"))
	{
		FVector Origin;
		FVector Extent;
		Actor.GetActorBounds(false, Origin, Extent);
		BasinOrigins.Add(Origin);
		BasinExtents.Add(Extent);
	}
	else if (ClassName.Contains("WaterBodyIsland") || ClassName.Contains("WaterBodyExclusionVolume"))
	{
		Modifiers.Add(Actor);
	}
}

int32 OrphanModifierCount = 0;
int32 OpenSplineIslandCount = 0;
FJsonArray ModifierIssues;

for (int32 Index = 0; Index < Modifiers.Num(); ++Index)
{
	AActor ModActor = Modifiers[Index];
	FVector ModOrigin;
	FVector ModExtent;
	ModActor.GetActorBounds(false, ModOrigin, ModExtent);

	bool bInsideBasin = false;
	for (int32 BasinIdx = 0; BasinIdx < BasinOrigins.Num(); ++BasinIdx)
	{
		FVector Delta = ModOrigin - BasinOrigins[BasinIdx];
		if (FMath::Abs(Delta.X) <= (ModExtent.X + BasinExtents[BasinIdx].X) &&
			FMath::Abs(Delta.Y) <= (ModExtent.Y + BasinExtents[BasinIdx].Y))
		{
			bInsideBasin = true;
			break;
		}
	}

	bool bIsIsland = ModActor.GetClass().GetName().Contains("WaterBodyIsland");
	bool bClosedLoop = true;
	if (bIsIsland)
	{
		bClosedLoop = Reflection::GetEditorPropertyBool(ModActor, "SplineComp.bClosedLoop");
	}

	if (!bInsideBasin)
	{
		OrphanModifierCount += 1;
	}
	if (bIsIsland && !bClosedLoop)
	{
		OpenSplineIslandCount += 1;
	}

	if (!bInsideBasin || (bIsIsland && !bClosedLoop))
	{
		FJsonObject Item;
		Item.SetStringField("actor", ModActor.GetActorNameOrLabel());
		Item.SetStringField("className", ModActor.GetClass().GetName());
		Item.SetBoolField("insideWaterBasin", bInsideBasin);
		Item.SetBoolField("closedSplineLoop", bClosedLoop);
		ModifierIssues.AddObject(Item);
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} water island/exclusion modifiers against {} oceans/lakes: {} orphans, {} open loops.", Modifiers.Num(), BasinOrigins.Num(), OrphanModifierCount, OpenSplineIslandCount);

FJsonObject Report;
Report.SetNumberField("oceanAndLakeCount", BasinOrigins.Num());
Report.SetNumberField("modifierCount", Modifiers.Num());
Report.SetNumberField("orphanModifierCount", OrphanModifierCount);
Report.SetNumberField("openSplineIslandCount", OpenSplineIslandCount);
Report.SetArrayField("issues", ModifierIssues);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
