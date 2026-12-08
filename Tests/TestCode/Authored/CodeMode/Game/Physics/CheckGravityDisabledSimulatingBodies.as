/**
 * @version v1
 * @summary Detects simulating rigid bodies with gravity disabled while suspended in mid-air without an intentional zero-gravity tag.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * check-gravity-disabled-simulating-bodies
 */
/**
 * @begin check-gravity-disabled-simulating-bodies
 * @summary Finds simulating primitives with gravity disabled and probes downward via line trace to measure suspension height above ground.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for gravity audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 GravityDisabledCount = 0;
int32 UntrackedAirborneCount = 0;
FJsonArray FlaggedBodies;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr || Actor.ActorHasTag(FName("ZeroGravityAllowed")))
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);
	for (int32 CompIdx = 0; CompIdx < Primitives.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Primitives[CompIdx];
		if (Prim == nullptr || !Prim.IsSimulatingPhysics())
		{
			continue;
		}

		if (!Prim.IsGravityEnabled())
		{
			GravityDisabledCount++;
			FVector Start = Prim.GetWorldLocation();
			FVector End = Start - FVector(0.0, 0.0, 2000.0);
			FHitResult Hit;
			FCollisionQueryParams Params;
			Params.AddIgnoredActor(Actor);

			bool bHitGround = World.LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_Visibility, Params);
			float64 HeightAboveGround = bHitGround ? (Start.Z - Hit.ImpactPoint.Z) : 2000.0;

			if (HeightAboveGround > 50.0)
			{
				UntrackedAirborneCount++;
				FJsonObject Entry;
				Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
				Entry.SetStringField("component", FString::Format("{}", Prim.GetName()));
				Entry.SetNumberField("heightAboveGroundCm", HeightAboveGround);
				Entry.SetBoolField("hitGroundWithin20m", bHitGround);
				FlaggedBodies.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("gravityDisabledSimulating", GravityDisabledCount);
Report.SetNumberField("untrackedAirborneCount", UntrackedAirborneCount);
Report.SetArrayField("flaggedBodies", FlaggedBodies);

if (UntrackedAirborneCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} untagged airborne simulating bodies with gravity disabled.", UntrackedAirborneCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Gravity audit checked {} zero-gravity bodies; none unexpectedly airborne.", GravityDisabledCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
