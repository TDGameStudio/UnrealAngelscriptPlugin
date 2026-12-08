/**
 * @version v1
 * @summary Audits all static mesh components in the current level to detect missing StaticMesh asset assignments.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-missing-static-mesh-refs
 */
/**
 * @begin check-missing-static-mesh-refs
 * @summary Separates empty AStaticMeshActor placeholders from multi-component Blueprint actors containing null StaticMesh slots.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for static mesh reference check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 TotalStaticMeshComps = 0;
int32 EmptyStaticMeshActors = 0;
int32 EmptyBlueprintMeshSlots = 0;
FJsonArray Findings;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UStaticMeshComponent> MeshComps;
	Actor.GetComponentsByClass(MeshComps);
	bool bIsPlainStaticMeshActor = Cast<AStaticMeshActor>(Actor) != nullptr;

	for (int32 CompIdx = 0; CompIdx < MeshComps.Num(); ++CompIdx)
	{
		UStaticMeshComponent MeshComp = MeshComps[CompIdx];
		if (MeshComp == nullptr)
		{
			continue;
		}

		TotalStaticMeshComps += 1;
		if (MeshComp.GetBoundsRadius() <= 0.0 && MeshComp.GetNumMaterials() == 0)
		{
			if (bIsPlainStaticMeshActor)
			{
				EmptyStaticMeshActors += 1;
			}
			else
			{
				EmptyBlueprintMeshSlots += 1;
			}

			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", MeshComp.GetName()));
			Item.SetBoolField("isPlainStaticMeshActor", bIsPlainStaticMeshActor);
			Findings.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("totalStaticMeshComponents", TotalStaticMeshComps);
Report.SetNumberField("emptyStaticMeshActors", EmptyStaticMeshActors);
Report.SetNumberField("emptyBlueprintMeshSlots", EmptyBlueprintMeshSlots);
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Static mesh reference check: {} components, {} empty StaticMeshActors, {} empty BP slots.", TotalStaticMeshComps, EmptyStaticMeshActors, EmptyBlueprintMeshSlots);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
