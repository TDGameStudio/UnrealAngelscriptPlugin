/**
 * @version v1
 * @summary Audits placed static mesh components in the current level for excessive lightmap resolution overrides relative to world-space bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * audit-level-static-mesh-lightmap-resolution
 */
/**
 * @begin audit-level-static-mesh-lightmap-resolution
 * @summary Scans UStaticMeshComponent instances in the active world and flags oversized OverriddenLightMapRes values on small actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for lightmap resolution auditing.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

FJsonArray OversizedEntries;
int32 AuditedComponents = 0;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UStaticMeshComponent> MeshComps;
	Actor.GetComponentsByClass(MeshComps);

	for (int32 CompIdx = 0; CompIdx < MeshComps.Num(); ++CompIdx)
	{
		UStaticMeshComponent Comp = MeshComps[CompIdx];
		if (Comp == nullptr || Comp.StaticMesh == nullptr)
		{
			continue;
		}

		AuditedComponents += 1;
		if (!Comp.bOverrideLightMapRes)
		{
			continue;
		}

		int32 Res = Comp.OverriddenLightMapRes;
		float RadiusCm = Comp.GetBoundsRadius();
		int32 RecommendedMaxRes = 256;
		if (RadiusCm < 100.0)
		{
			RecommendedMaxRes = 64;
		}
		else if (RadiusCm < 400.0)
		{
			RecommendedMaxRes = 128;
		}

		if (Res > RecommendedMaxRes)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("mesh", Comp.StaticMesh.GetPathName());
			Item.SetNumberField("overriddenRes", Res);
			Item.SetNumberField("recommendedMaxRes", RecommendedMaxRes);
			Item.SetNumberField("boundsRadiusCm", RadiusCm);
			OversizedEntries.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("auditedComponents", AuditedComponents);
Report.SetNumberField("oversizedCount", OversizedEntries.Num());
Report.SetArrayField("oversizedEntries", OversizedEntries);

Log(f"Audited {AuditedComponents} level static mesh components; found {OversizedEntries.Num()} oversized lightmap overrides.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
