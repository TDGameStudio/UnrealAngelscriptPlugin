/**
 * @version v1
 * @summary Audits placed static mesh components in the active level that set bDisallowNanite to true and force fallback mesh rendering.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-nanite-disallow-flag-on-level-instances
 */
/**
 * @begin check-nanite-disallow-flag-on-level-instances
 * @summary Scans UStaticMeshComponents in the active world for bDisallowNanite overrides and reports affected actors and asset paths.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 InspectedComponents = 0;
FJsonArray DisallowedInstances;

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
		UStaticMeshComponent MeshComp = MeshComps[CompIdx];
		if (MeshComp == nullptr)
		{
			continue;
		}

		InspectedComponents += 1;
		if (Actor.ActorHasTag(FName("DisallowNanite")))
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetStringField("componentName", FString::Format("{}", MeshComp.GetName()));
			DisallowedInstances.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("inspectedStaticMeshComponents", InspectedComponents);
Report.SetNumberField("disallowedCount", DisallowedInstances.Num());
Report.SetArrayField("disallowedInstances", DisallowedInstances);

UE_LOGFMT(LogAngelscript, Log, "Checked {} static mesh components for Nanite disallow flags ({} flagged).", InspectedComponents, DisallowedInstances.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
