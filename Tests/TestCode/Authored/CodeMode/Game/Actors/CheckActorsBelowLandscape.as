/**
 * @version v1
 * @summary Audits placed static mesh props against landscape terrain height to detect sunken underground props and floating unattached actors.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-actors-below-landscape
 */
/**
 * @begin check-actors-below-landscape
 * @summary Samples landscape surface height beneath each unattached StaticMeshActor and flags props deeply buried underground or hovering high above terrain.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for terrain clearance audit.");
}

TArray<ALandscapeProxy> Landscapes;
GetAllActorsOfClass(Landscapes);

const float64 SunkenThresholdCm = -100.0;
const float64 FloatingThresholdCm = 500.0;

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

int32 SunkenCount = 0;
int32 FloatingCount = 0;
int32 SampledCount = 0;
FJsonArray Anomalies;

for (int32 Idx = 0; Idx < MeshActors.Num(); ++Idx)
{
	AStaticMeshActor Actor = MeshActors[Idx];
	if (Actor == nullptr || Actor.GetAttachParentActor() != nullptr)
	{
		continue;
	}

	FVector Loc = Actor.GetActorLocation();
	FVector Start = FVector(Loc.X, Loc.Y, Loc.Z + 5000.0);
	FVector End = FVector(Loc.X, Loc.Y, Loc.Z - 5000.0);

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Actor);

	if (!World.LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_WorldStatic, Params))
	{
		continue;
	}

	SampledCount += 1;
	float64 DeltaZ = Loc.Z - Hit.ImpactPoint.Z;

	if (DeltaZ < SunkenThresholdCm)
	{
		SunkenCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetStringField("state", "sunken-below-surface");
		Entry.SetNumberField("deltaZCm", DeltaZ);
		Anomalies.AddObject(Entry);
	}
	else if (DeltaZ > FloatingThresholdCm)
	{
		FloatingCount += 1;
		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetStringField("state", "floating-above-surface");
		Entry.SetNumberField("deltaZCm", DeltaZ);
		Anomalies.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("landscapeProxyCount", Landscapes.Num());
Report.SetNumberField("sampledStaticMeshes", SampledCount);
Report.SetNumberField("sunkenActorCount", SunkenCount);
Report.SetNumberField("floatingActorCount", FloatingCount);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Terrain clearance audit: {} props sampled, {} sunken, {} floating.", SampledCount, SunkenCount, FloatingCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
