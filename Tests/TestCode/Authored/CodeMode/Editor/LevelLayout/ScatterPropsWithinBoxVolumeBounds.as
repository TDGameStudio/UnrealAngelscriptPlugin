/**
 * @version v1
 * @summary Procedurally scatters static mesh prop markers inside a tagged scatter volume by sampling deterministic XY points and tracing to ground.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * scatter-props-within-box-volume-bounds
 */
/**
 * @begin scatter-props-within-box-volume-bounds
 * @summary Reads the world bounds of a ScatterZone actor, generates seeded candidate coordinates, traces downward for ground, and spawns actors on valid hits.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available.");
}

TArray<AActor> ScatterZones;
GetAllActorsOfClassWithTag(FName("ScatterZone"), ScatterZones);

FJsonObject Report;

if (ScatterZones.Num() == 0 || ScatterZones[0] == nullptr)
{
	UE_LOGFMT(LogAngelscript, Warning, "No actor tagged ScatterZone was found to define scatter bounds.");
	Report.SetBoolField("zoneFound", false);
	Report.SetNumberField("spawnedCount", 0);
	CodeMode::SetResultJson(Report.SaveToString(false));
}
else
{
	AActor Zone = ScatterZones[0];
	FVector BoundsOrigin;
	FVector BoundsExtent;
	Zone.GetActorBounds(false, BoundsOrigin, BoundsExtent);

	int32 Seed = 9001;
	int32 DesiredSamples = 12;
	FRandomStream Stream(Seed);

	int32 SpawnedCount = 0;
	int32 MissedGroundCount = 0;
	FJsonArray SpawnedLabels;

	for (int32 SampleIndex = 0; SampleIndex < DesiredSamples; ++SampleIndex)
	{
		float64 SampleX = BoundsOrigin.X + Stream.RandRange(float64(float32(-BoundsExtent.X)), float64(float32(BoundsExtent.X)));
		float64 SampleY = BoundsOrigin.Y + Stream.RandRange(float64(float32(-BoundsExtent.Y)), float64(float32(BoundsExtent.Y)));
		FVector TraceStart(SampleX, SampleY, BoundsOrigin.Z + BoundsExtent.Z + 50.0);
		FVector TraceEnd(SampleX, SampleY, BoundsOrigin.Z - BoundsExtent.Z - 500.0);

		FCollisionQueryParams QueryParams;
		QueryParams.AddIgnoredActor(Zone);

		FHitResult Hit;
		bool bHit = World.LineTraceSingleByChannel(
			Hit,
			TraceStart,
			TraceEnd,
			ECollisionChannel::ECC_Visibility,
			QueryParams
		);

		if (!bHit)
		{
			MissedGroundCount += 1;
			continue;
		}

		FRotator RandomYaw(0.0, Stream.RandRange(float64(0.0f), float64(360.0f)), 0.0);
		AActor Spawned = SpawnActor(AStaticMeshActor::StaticClass(), Hit.ImpactPoint, RandomYaw);
		if (Spawned == nullptr)
		{
			continue;
		}

		Spawned.Modify();
		Spawned.Tags.Add(FName("Procedural/ScatteredProps"));
		Spawned.Tags.Add(FName("ProceduralScatter"));
		SpawnedCount += 1;
		SpawnedLabels.AddString(Spawned.GetActorNameOrLabel());
	}

	Report.SetBoolField("zoneFound", true);
	Report.SetStringField("zoneActor", Zone.GetActorNameOrLabel());
	Report.SetNumberField("seed", Seed);
	Report.SetNumberField("requestedSamples", DesiredSamples);
	Report.SetNumberField("spawnedCount", SpawnedCount);
	Report.SetNumberField("missedGroundCount", MissedGroundCount);
	Report.SetArrayField("spawnedActors", SpawnedLabels);

	UE_LOGFMT(LogAngelscript, Log, "Scattered {} procedural props inside {} ({} missed ground).", SpawnedCount, Zone.GetActorNameOrLabel(), MissedGroundCount);
	CodeMode::SetResultJson(Report.SaveToString(false));
}
/** @end */
