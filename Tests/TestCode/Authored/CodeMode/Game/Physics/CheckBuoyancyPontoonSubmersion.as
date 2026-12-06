/**
 * @version v1
 * @summary Audits active Water Buoyancy components for pontoon count budgets, submersion depths, and permanently sunk floating actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WaterBuoyancy
 *
 * check-buoyancy-pontoon-submersion
 */
/**
 * @begin check-buoyancy-pontoon-submersion
 * @summary Inspects UBuoyancyComponent pontoon arrays, active submersion counts, and water depth readings to catch over-sampled or sunken actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for Water Buoyancy pontoon audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 BuoyancyCount = 0;
int32 FlaggedCount = 0;
int32 MaxRecommendedPontoons = 8;
FJsonArray FlaggedActors;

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

		BuoyancyCount++;
		FWaterBuoyancyPontoonSummary Summary = WaterBuoyancyDebug::GetPontoonSummary(Buoy);
		bool bZeroPontoons = Summary.PontoonCount <= 0;
		bool bTooManyPontoons = Summary.PontoonCount > MaxRecommendedPontoons;
		bool bDeeplySunk = Summary.bIsInWaterBody && Summary.MaxSubmersionDepthCm > 500.0f;

		if (bZeroPontoons || bTooManyPontoons || bDeeplySunk)
		{
			FlaggedCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetNumberField("pontoonCount", Summary.PontoonCount);
			Item.SetNumberField("submergedPontoons", Summary.SubmergedPontoonCount);
			Item.SetNumberField("maxSubmersionDepthCm", Summary.MaxSubmersionDepthCm);
			Item.SetBoolField("inWaterBody", Summary.bIsInWaterBody);
			FlaggedActors.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", f"{World.GetName()}");
Report.SetNumberField("buoyancyComponents", BuoyancyCount);
Report.SetNumberField("flaggedCount", FlaggedCount);
Report.SetArrayField("flaggedActors", FlaggedActors);

if (FlaggedCount > 0)
{
	Warning(f"Found {FlaggedCount} Buoyancy components with zero pontoons, excessive pontoon probes, or deep submersion.");
}
else
{
	Log(f"Audited {BuoyancyCount} Water Buoyancy components within pontoon and submersion budgets.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
