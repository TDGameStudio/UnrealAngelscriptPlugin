/**
 * @version v1
 * @summary Read-only world and actor scene inspection filtering by location, hidden state, and actor tags into a structured JSON summary.
 * @topic CodeMode
 * @topic CodeModeGame
 *
 * inspect-world-and-filter-actors
 * inspect-tagged-actors-summary
 */
/**
 * @begin inspect-world-and-filter-actors
 * @summary Statements snippet inspecting GetCurrentWorld, World.GetWorldType, and GetAllActorsOfClass, filtering visible actors near the origin into JSON.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for scene inspection.");
}

EWorldType WorldType = World.GetWorldType();
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 HiddenCount = 0;
int32 NearOriginCount = 0;
const float64 MaxRadius = 5000.0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Current = AllActors[Index];
	if (Current == nullptr)
	{
		continue;
	}

	if (Current.IsHidden())
	{
		HiddenCount += 1;
		continue;
	}

	FVector Location = Current.GetActorLocation();
	if (Location.Size() <= MaxRadius)
	{
		NearOriginCount += 1;
	}
}

Log(f"Inspected {AllActors.Num()} actors in world {World.GetName()}.");
CodeMode::SetResultJson("{" + f"\"worldName\":\"{World.GetName()}\",\"isGameWorld\":{WorldType == EWorldType::Game},\"totalActors\":{AllActors.Num()},\"hiddenActors\":{HiddenCount},\"nearOriginVisibleActors\":{NearOriginCount}" + "}");
/** @end */
/**
 * @begin inspect-tagged-actors-summary
 * @summary Statements snippet querying actors with a specific FName tag via GetAllActorsOfClassWithTag and reporting their labels and coordinates.
 * @topic CodeMode
 */
TArray<AActor> TaggedActors;
GetAllActorsOfClassWithTag(n"CodeModeTarget", TaggedActors);

int32 ValidTagged = 0;
float64 SumZ = 0.0;
for (int32 Index = 0; Index < TaggedActors.Num(); ++Index)
{
	AActor Current = TaggedActors[Index];
	if (Current == nullptr)
	{
		continue;
	}

	ValidTagged += 1;
	SumZ += Current.GetActorLocation().Z;
}

Log(f"Found {ValidTagged} actors tagged CodeModeTarget.");
CodeMode::SetResultJson("{" + f"\"taggedCount\":{ValidTagged},\"sumZ\":{SumZ}" + "}");
/** @end */
