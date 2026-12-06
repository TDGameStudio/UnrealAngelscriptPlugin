/**
 * @version v1
 * @summary Audit runtime StaticMeshComponents with World Position Offset enabled that lack a WPO disable distance cutoff.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-nanite-world-position-offset-disable-distance
 */
/**
 * @begin audit-nanite-world-position-offset-disable-distance
 * @summary Iterates visible UStaticMeshComponent instances to flag components evaluating WPO at unlimited distance, inflating programmable rasterization.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for WPO disable distance audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 ScannedComponents = 0;
int32 WpoEnabledCount = 0;
int32 UnboundedWpoCount = 0;
FJsonArray Offenders;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UStaticMeshComponent> MeshComps;
	Actor.GetComponentsByClass(MeshComps);
	for (int32 CompIdx = 0; CompIdx < MeshComps.Num(); ++CompIdx)
	{
		UStaticMeshComponent Comp = MeshComps[CompIdx];
		if (Comp == nullptr || !Comp.IsVisible())
		{
			continue;
		}

		ScannedComponents += 1;
		if (!Comp.bEvaluateWorldPositionOffset)
		{
			continue;
		}

		WpoEnabledCount += 1;
		if (Comp.WorldPositionOffsetDisableDistance <= 0)
		{
			UnboundedWpoCount += 1;
			if (Offenders.Num() < 35)
			{
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("component", Comp.GetName());
				Item.SetNumberField("wpoDisableDistance", Comp.WorldPositionOffsetDisableDistance);
				Item.SetNumberField("boundsRadius", Comp.GetBoundsRadius());
				Item.SetNumberField("materialCount", Comp.GetNumMaterials());
				Offenders.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("scannedMeshComponents", ScannedComponents);
Report.SetNumberField("wpoEnabledComponents", WpoEnabledCount);
Report.SetNumberField("unboundedWpoOffenders", UnboundedWpoCount);
Report.SetArrayField("offenderSamples", Offenders);

if (UnboundedWpoCount > 0)
{
	Warning(f"Found {UnboundedWpoCount} visible static mesh components with unbounded WPO evaluation.");
}
Log(f"WPO disable distance audit: {UnboundedWpoCount}/{WpoEnabledCount} WPO-active components lack a distance cutoff.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
