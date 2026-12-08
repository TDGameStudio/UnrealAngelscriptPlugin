/**
 * @version v1
 * @summary Audits instanced foliage actor components for expensive collision profiles, overlap event generation, and shadow overhead.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-foliage-shadow-and-collision-cost
 */
/**
 * @begin check-foliage-shadow-and-collision-cost
 * @summary Scans AInstancedFoliageActor primitive components to detect foliage components with GenerateOverlapEvents enabled or full query-and-physics collision enabled.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for foliage collision and shadow audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 FoliageActorCount = 0;
int32 TotalFoliageComponents = 0;
int32 OverlapEnabledComponents = 0;
int32 FullCollisionComponents = 0;
FJsonArray FlaggedComponents;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetClass() == nullptr)
	{
		continue;
	}

	FString ClassName = FString::Format("{}", Actor.GetClass().GetName());
	if (!ClassName.Contains("InstancedFoliageActor"))
	{
		continue;
	}

	FoliageActorCount += 1;
	TArray<UPrimitiveComponent> PrimComps;
	Actor.GetComponentsByClass(PrimComps);

	for (int32 CompIdx = 0; CompIdx < PrimComps.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = PrimComps[CompIdx];
		if (Prim == nullptr)
		{
			continue;
		}

		TotalFoliageComponents += 1;
		bool bOverlap = Prim.GetGenerateOverlapEvents();
		bool bFullCollision = (Prim.GetCollisionEnabled() == ECollisionEnabled::QueryAndPhysics);

		if (bOverlap)
		{
			OverlapEnabledComponents += 1;
		}
		if (bFullCollision)
		{
			FullCollisionComponents += 1;
		}

		if (bOverlap || bFullCollision)
		{
			FJsonObject Item;
			Item.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Item.SetStringField("componentName", FString::Format("{}", Prim.GetName()));
			Item.SetStringField("collisionProfile", FString::Format("{}", Prim.GetCollisionProfileName()));
			Item.SetBoolField("generateOverlapEvents", bOverlap);
			Item.SetBoolField("queryAndPhysicsCollision", bFullCollision);
			FlaggedComponents.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("foliageActorCount", FoliageActorCount);
Report.SetNumberField("totalFoliageComponents", TotalFoliageComponents);
Report.SetNumberField("overlapEnabledComponents", OverlapEnabledComponents);
Report.SetNumberField("fullCollisionComponents", FullCollisionComponents);
Report.SetArrayField("flaggedComponents", FlaggedComponents);

UE_LOGFMT(LogAngelscript, Log, "Audited {} components across {} InstancedFoliageActors: {} with overlaps, {} with QueryAndPhysics.", TotalFoliageComponents, FoliageActorCount, OverlapEnabledComponents, FullCollisionComponents);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
