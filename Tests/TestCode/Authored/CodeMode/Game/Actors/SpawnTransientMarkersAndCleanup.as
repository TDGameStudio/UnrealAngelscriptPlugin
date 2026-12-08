/**
 * @version v1
 * @summary Spawns temporary bounding-box corner markers around a tagged actor, validates their placement, and destroys them cleanly.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * spawn-transient-markers-and-cleanup
 */
/**
 * @begin spawn-transient-markers-and-cleanup
 * @summary Spawns eight ATargetPoint markers at the AABB corners of the first QAValidationTarget actor, records distances, and calls DestroyActor on each marker.
 * @topic CodeMode
 */
TArray<AActor> Targets;
GetAllActorsOfClassWithTag(FName("QAValidationTarget"), Targets);

FVector Center(0.0, 0.0, 100.0);
FVector Extent(150.0, 150.0, 100.0);
FString TargetName = "DefaultSyntheticBounds";

if (Targets.Num() > 0 && Targets[0] != nullptr)
{
	Targets[0].GetActorBounds(false, Center, Extent);
	TargetName = Targets[0].GetActorNameOrLabel();
}

TArray<AActor> SpawnedMarkers;
FJsonArray CornerRecords;

for (int32 SignX = -1; SignX <= 1; SignX += 2)
{
	for (int32 SignY = -1; SignY <= 1; SignY += 2)
	{
		for (int32 SignZ = -1; SignZ <= 1; SignZ += 2)
		{
			FVector Corner = Center + FVector(Extent.X * SignX, Extent.Y * SignY, Extent.Z * SignZ);
			AActor Marker = SpawnActor(ATargetPoint::StaticClass(), Corner, FRotator::ZeroRotator);
			if (Marker == nullptr)
			{
				continue;
			}

			Marker.Tags.Add(FName("TransientBoundsMarker"));
			SpawnedMarkers.Add(Marker);

			FJsonObject CornerObj;
			CornerObj.SetStringField("marker", Marker.GetActorNameOrLabel());
			CornerObj.SetNumberField("distanceFromCenter", (Center).Distance(Marker.GetActorLocation()));
			CornerRecords.AddObject(CornerObj);
		}
	}
}

int32 DestroyedCount = 0;
for (int32 Index = 0; Index < SpawnedMarkers.Num(); ++Index)
{
	if (SpawnedMarkers[Index] != nullptr)
	{
		SpawnedMarkers[Index].DestroyActor();
		DestroyedCount += 1;
	}
}

FJsonObject Report;
Report.SetStringField("target", TargetName);
Report.SetNumberField("spawnedCount", SpawnedMarkers.Num());
Report.SetNumberField("destroyedCount", DestroyedCount);
Report.SetArrayField("corners", CornerRecords);

UE_LOGFMT(LogAngelscript, Log, "Validated {} corner markers for {} and destroyed {}.", SpawnedMarkers.Num(), TargetName, DestroyedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
