/**
 * @version v1
 * @summary Queries loaded world actors intersecting a region of interest box and flags actors whose bounds spill far outside the query volume.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * find-intersecting-wp-actors-in-bounds
 */
/**
 * @begin find-intersecting-wp-actors-in-bounds
 * @summary Tests loaded actor bounding boxes against an AABB region of interest and reports intersecting labels and spillover actors.
 * @topic CodeMode
 */
UWorld World = CodeMode::GetWorld();
if (World == nullptr)
{
	Throw("No active world bound for intersecting region query.");
}

FVector RegionCenter = FVector(0.0, 0.0, 0.0);
FVector RegionExtent = FVector(5000.0, 5000.0, 5000.0);

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray IntersectingActors;
int32 SpilloverCount = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr)
	{
		continue;
	}

	FVector Origin;
	FVector Extent;
	Actor.GetActorBounds(false, Origin, Extent);

	bool bIntersects = FMath::Abs(Origin.X - RegionCenter.X) <= (Extent.X + RegionExtent.X)
		&& FMath::Abs(Origin.Y - RegionCenter.Y) <= (Extent.Y + RegionExtent.Y)
		&& FMath::Abs(Origin.Z - RegionCenter.Z) <= (Extent.Z + RegionExtent.Z);

	if (!bIntersects)
	{
		continue;
	}

	bool bSpills = (Extent.X > RegionExtent.X) || (Extent.Y > RegionExtent.Y) || (Extent.Z > RegionExtent.Z);
	if (bSpills)
	{
		SpilloverCount += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("label", Actor.GetActorNameOrLabel());
	Entry.SetBoolField("spillsOutsideRegion", bSpills);
	IntersectingActors.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("worldName", World.GetName().ToString());
Report.SetNumberField("scannedActors", AllActors.Num());
Report.SetNumberField("intersectingCount", IntersectingActors.Num());
Report.SetNumberField("spilloverCount", SpilloverCount);
Report.SetArrayField("intersectingActors", IntersectingActors);

UE_LOGFMT(LogAngelscript, Log, "Found {} actors intersecting region ({} spillover).", IntersectingActors.Num(), SpilloverCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
