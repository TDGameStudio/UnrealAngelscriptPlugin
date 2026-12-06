/**
 * @version v1
 * @summary Audits level static mesh components with World Position Offset disabled distance left at zero, risking continuous Virtual Shadow Map cache invalidations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-world-position-offset-disable-distance-for-vsm
 */
/**
 * @begin audit-world-position-offset-disable-distance-for-vsm
 * @summary Scans shadow-casting static mesh components in the active world and reports those with WorldPositionOffsetDisableDistance set to zero.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray UnboundedWpoActors;
int32 ShadowCastingCount = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	UStaticMeshComponent MeshComp = Actor.StaticMeshComponent;
	if (MeshComp == nullptr || !MeshComp.CastShadow)
	{
		continue;
	}

	ShadowCastingCount += 1;
	if (MeshComp.WorldPositionOffsetDisableDistance <= 0)
	{
		bool bLikelyAnimatedMesh = Actor.ActorHasTag(n"Foliage") || Actor.ActorHasTag(n"Cloth") || Actor.ActorHasTag(n"WPO");
		if (bLikelyAnimatedMesh || MeshComp.bEvaluateWorldPositionOffset)
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetBoolField("evaluateWorldPositionOffset", MeshComp.bEvaluateWorldPositionOffset);
			Entry.SetNumberField("wpoDisableDistance", MeshComp.WorldPositionOffsetDisableDistance);
			Entry.SetNumberField("boundsRadiusCm", MeshComp.Bounds.SphereRadius);
			UnboundedWpoActors.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("shadowCastingStaticMeshes", ShadowCastingCount);
Report.SetNumberField("unboundedWpoCount", UnboundedWpoActors.Num());
Report.SetArrayField("unboundedWpoActors", UnboundedWpoActors);

if (UnboundedWpoActors.Num() > 0)
{
	Warning(f"Found {UnboundedWpoActors.Num()} shadow-casting WPO meshes with WorldPositionOffsetDisableDistance == 0.");
}
else
{
	Log(f"All {ShadowCastingCount} shadow-casting static mesh actors have bounded VSM WPO disable distances.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
