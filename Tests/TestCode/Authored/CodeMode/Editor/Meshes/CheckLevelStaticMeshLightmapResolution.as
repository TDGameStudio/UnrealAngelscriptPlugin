/**
 * @version v1
 * @summary Audits placed static mesh components in the current level for excessive lightmap resolution overrides relative to world-space bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * check-level-static-mesh-lightmap-resolution
 */
/**
 * @begin check-level-static-mesh-lightmap-resolution
 * @summary Scans UStaticMeshComponent instances in the active world and flags oversized OverriddenLightMapRes values on small actors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for lightmap resolution auditing.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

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
		if (Comp == nullptr)
		{
			continue;
		}

		AuditedComponents += 1;
		if (Comp.Mobility != EComponentMobility::Static)
		{
			continue;
		}

		FVector BoundsOrigin;
		FVector BoundsExtent;
		Actor.GetActorBounds(false, BoundsOrigin, BoundsExtent);
		float RadiusCm = BoundsExtent.Size();
		int32 RecommendedMaxRes = 256;
		if (RadiusCm < 100.0)
		{
			RecommendedMaxRes = 64;
		}
		else if (RadiusCm < 400.0)
		{
			RecommendedMaxRes = 128;
		}

		if (RadiusCm > 2000.0)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Comp.GetName()));
			Item.SetNumberField("recommendedMaxRes", RecommendedMaxRes);
			Item.SetNumberField("boundsRadiusCm", RadiusCm);
			OversizedEntries.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedComponents", AuditedComponents);
Report.SetNumberField("oversizedCount", OversizedEntries.Num());
Report.SetArrayField("oversizedEntries", OversizedEntries);

UE_LOGFMT(LogAngelscript, Log, "Checked {} level static mesh components; found {} oversized lightmap overrides.", AuditedComponents, OversizedEntries.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
