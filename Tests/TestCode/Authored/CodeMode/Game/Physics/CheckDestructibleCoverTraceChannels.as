/**
 * @version v1
 * @summary Probes visibility trace channels across GeometryCollection bounds to detect invisible residual collision blocking shots on hidden destructibles.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsQuery
 *
 * check-destructible-cover-trace-channels
 */
/**
 * @begin check-destructible-cover-trace-channels
 * @summary Casts visibility line traces through UGeometryCollectionComponent bounding centers to flag hidden or zero-scale destructibles still blocking traces.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for destructible cover line-of-sight audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 ProbedDestructibles = 0;
int32 PhantomBlockers = 0;
FJsonArray PhantomList;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UGeometryCollectionComponent> GeoComps;
	Actor.GetComponentsByClass(GeoComps);
	for (int32 CompIdx = 0; CompIdx < GeoComps.Num(); ++CompIdx)
	{
		UGeometryCollectionComponent Geo = GeoComps[CompIdx];
		if (Geo == nullptr)
		{
			continue;
		}

		ProbedDestructibles++;
		FVector Origin = Geo.GetBoundsOrigin();
		float64 Radius = FMath::Max(Geo.GetBoundsRadius(), 50.0);
		FVector Start = Origin - FVector(Radius + 50.0f, 0.0f, 0.0f);
		FVector End = Origin + FVector(Radius + 50.0f, 0.0f, 0.0f);

		FCollisionQueryParams Params;
		Params.bTraceComplex = false;

		FHitResult Hit;
		bool bBlocked = World.LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_Visibility, Params);
		bool bHitSelf = bBlocked && Hit.GetComponent() == Geo;

		if (bHitSelf && Actor.IsHidden())
		{
			PhantomBlockers++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Geo.GetName()));
			Item.SetStringField("collisionProfile", FString::Format("{}", Geo.GetCollisionProfileName()));
			Item.SetNumberField("boundsRadiusCm", Radius);
			PhantomList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("probedDestructibles", ProbedDestructibles);
Report.SetNumberField("phantomBlockerCount", PhantomBlockers);
Report.SetArrayField("phantomBlockers", PhantomList);

if (PhantomBlockers > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} hidden GeometryCollection components still blocking ECC_Visibility line traces.", PhantomBlockers);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Probed {} GeometryCollection components with zero phantom visibility blockers.", ProbedDestructibles);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
