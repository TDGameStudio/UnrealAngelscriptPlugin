/**
 * @version v1
 * @summary Conforms tagged terrain props to the active landscape surface elevation with a configurable embed depth.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * conform-props-to-landscape-height
 */
/**
 * @begin conform-props-to-landscape-height
 * @summary Queries ALandscapeProxy::GetHeightAtLocation for each TerrainProp actor and embeds it slightly into the terrain to prevent floating edges.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available.");
}

TArray<ALandscapeProxy> Landscapes;
GetAllActorsOfClass(Landscapes);

TArray<AActor> TerrainProps;
GetAllActorsOfClassWithTag(FName("TerrainProp"), TerrainProps);

float64 EmbedDepthCm = 4.0;
int32 ConformedCount = 0;
int32 OutOfBoundsCount = 0;
FJsonArray UpdatedProps;

if (Landscapes.Num() == 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "No ALandscapeProxy found in the current world; skipping landscape height conform.");
}
else
{
	for (int32 Index = 0; Index < TerrainProps.Num(); ++Index)
	{
		AActor Prop = TerrainProps[Index];
		if (Prop == nullptr)
		{
			continue;
		}

		FVector Location = Prop.GetActorLocation();
		FHitResult GroundHit;
		FCollisionQueryParams TraceParams;
		TraceParams.AddIgnoredActor(Prop);
		FVector TraceStart = FVector(Location.X, Location.Y, Location.Z + 2000.0);
		FVector TraceEnd = FVector(Location.X, Location.Y, Location.Z - 5000.0);
		if (!World.LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECollisionChannel::ECC_Visibility, TraceParams))
		{
			OutOfBoundsCount += 1;
			continue;
		}

		float64 TargetZ = GroundHit.ImpactPoint.Z - EmbedDepthCm;
		FVector AdjustedLocation(Location.X, Location.Y, TargetZ);
		Prop.Modify();
		{ USceneComponent _Root = Prop.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(AdjustedLocation, false, _Sweep, true); } }
		ConformedCount += 1;

		FJsonObject Entry;
		Entry.SetStringField("actor", Prop.GetActorNameOrLabel());
		Entry.SetNumberField("previousZ", Location.Z);
		Entry.SetNumberField("conformedZ", TargetZ);
		UpdatedProps.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("landscapeCount", Landscapes.Num());
Report.SetNumberField("propCount", TerrainProps.Num());
Report.SetNumberField("conformedCount", ConformedCount);
Report.SetNumberField("outOfBoundsCount", OutOfBoundsCount);
Report.SetNumberField("embedDepthCm", EmbedDepthCm);
Report.SetArrayField("updatedProps", UpdatedProps);

UE_LOGFMT(LogAngelscript, Log, "Conformed {} terrain props to landscape height ({} outside landscape bounds).", ConformedCount, OutOfBoundsCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
