/**
 * @version v1
 * @summary Computes the combined XY footprint of all landscape proxies and flags placed actors sitting outside the playable terrain envelope.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-actors-outside-landscape-bounds
 */
/**
 * @begin check-actors-outside-landscape-bounds
 * @summary Aggregates ALandscapeProxy component bounds into a world XY rectangle with a safety margin and reports AStaticMeshActor instances located outside the playable envelope.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for playable landscape bounds audit.");
}

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

float64 MinX = 1000000000.0;
float64 MaxX = -1000000000.0;
float64 MinY = 1000000000.0;
float64 MaxY = -1000000000.0;
bool bHasTerrainBounds = false;

for (int32 Index = 0; Index < Proxies.Num(); ++Index)
{
	ALandscapeProxy Proxy = Proxies[Index];
	if (Proxy == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Comps;
	Proxy.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		UPrimitiveComponent Comp = Comps[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		FVector Origin = Comp.GetBoundsOrigin();
		FVector Extent = Comp.GetBoundsExtent();
		MinX = FMath::Min(MinX, Origin.X - Extent.X);
		MaxX = FMath::Max(MaxX, Origin.X + Extent.X);
		MinY = FMath::Min(MinY, Origin.Y - Extent.Y);
		MaxY = FMath::Max(MaxY, Origin.Y + Extent.Y);
		bHasTerrainBounds = true;
	}
}

const float64 MarginCm = 5000.0;
FJsonArray OutOfBoundsActors;
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

if (bHasTerrainBounds)
{
	for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
	{
		AStaticMeshActor MeshActor = MeshActors[Index];
		if (MeshActor == nullptr || MeshActor.IsHidden())
		{
			continue;
		}

		FVector Loc = MeshActor.GetActorLocation();
		bool bOutside = (Loc.X < MinX - MarginCm) || (Loc.X > MaxX + MarginCm)
			|| (Loc.Y < MinY - MarginCm) || (Loc.Y > MaxY + MarginCm);

		if (bOutside)
		{
			FJsonObject Entry;
			Entry.SetStringField("label", MeshActor.GetActorNameOrLabel());
			Entry.SetNumberField("x", Loc.X);
			Entry.SetNumberField("y", Loc.Y);
			Entry.SetNumberField("z", Loc.Z);
			OutOfBoundsActors.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetBoolField("hasTerrainBounds", bHasTerrainBounds);
Report.SetNumberField("marginCm", MarginCm);
Report.SetNumberField("inspectedStaticMeshActors", MeshActors.Num());
Report.SetNumberField("outOfBoundsCount", OutOfBoundsActors.Num());
Report.SetArrayField("outOfBoundsActors", OutOfBoundsActors);

if (OutOfBoundsActors.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} StaticMeshActors outside playable landscape bounds.", OutOfBoundsActors.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Checked {} StaticMeshActors against playable landscape bounds with zero outliers.", MeshActors.Num());
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
