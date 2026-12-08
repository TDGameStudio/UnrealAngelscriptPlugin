/**
 * @version v1
 * @summary Audits active Buoyancy components that continue ticking water surface queries while completely outside any WaterBody bounds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WaterBuoyancy
 *
 * check-buoyancy-water-body-overlap
 */
/**
 * @begin check-buoyancy-water-body-overlap
 * @summary Checks UBuoyancyComponent tick activation against active water body overlaps to catch dry-land props running unnecessary pontoon queries.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for dry-land buoyancy tick audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 TotalBuoyancy = 0;
int32 DryLandTickingCount = 0;
FJsonArray DryLandActors;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UBuoyancyComponent> BuoyComps;
	Actor.GetComponentsByClass(BuoyComps);
	for (int32 CompIdx = 0; CompIdx < BuoyComps.Num(); ++CompIdx)
	{
		UBuoyancyComponent Buoy = BuoyComps[CompIdx];
		if (Buoy == nullptr)
		{
			continue;
		}

		TotalBuoyancy++;
		FWaterBuoyancyOverlapStatus Overlap = WaterBuoyancyDebug::GetWaterOverlapStatus(Buoy);
		if (Overlap.bIsComponentTickEnabled && Overlap.OverlappingWaterBodyCount == 0)
		{
			DryLandTickingCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Buoy.GetName()));
			Item.SetNumberField("nearestWaterDistanceCm", Overlap.NearestWaterBodyDistanceCm);
			Item.SetBoolField("keepFloatingInWater", Overlap.bKeepFloatingObjectsInWater);
			DryLandActors.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalBuoyancyComponents", TotalBuoyancy);
Report.SetNumberField("dryLandTickingCount", DryLandTickingCount);
Report.SetArrayField("dryLandTickingActors", DryLandActors);

if (DryLandTickingCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Buoyancy components actively ticking with zero overlapping WaterBody actors.", DryLandTickingCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} Buoyancy components with no idle dry-land water queries.", TotalBuoyancy);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
