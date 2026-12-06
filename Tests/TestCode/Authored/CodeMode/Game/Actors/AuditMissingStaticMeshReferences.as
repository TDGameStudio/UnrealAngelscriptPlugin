/**
 * @version v1
 * @summary Audits all static mesh components in the current level to detect missing StaticMesh asset assignments.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-missing-static-mesh-references
 */
/**
 * @begin audit-missing-static-mesh-references
 * @summary Separates empty AStaticMeshActor placeholders from multi-component Blueprint actors containing null StaticMesh slots.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for static mesh reference audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 TotalMeshComponents = 0;
int32 EmptyStaticMeshActors = 0;
int32 BrokenBlueprintMeshComponents = 0;
FJsonArray BrokenEntries;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UStaticMeshComponent> MeshComps;
	Actor.GetComponentsByClass(MeshComps);
	TotalMeshComponents += MeshComps.Num();

	bool bIsPlainStaticMeshActor = Cast<AStaticMeshActor>(Actor) != nullptr;
	for (int32 CompIdx = 0; CompIdx < MeshComps.Num(); ++CompIdx)
	{
		UStaticMeshComponent MeshComp = MeshComps[CompIdx];
		if (MeshComp == nullptr || MeshComp.StaticMesh != nullptr)
		{
			continue;
		}

		if (bIsPlainStaticMeshActor)
		{
			EmptyStaticMeshActors += 1;
		}
		else
		{
			BrokenBlueprintMeshComponents += 1;
		}

		FJsonObject Entry;
		Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
		Entry.SetStringField("component", f"{MeshComp.GetName()}");
		Entry.SetBoolField("isPlainStaticMeshActor", bIsPlainStaticMeshActor);
		Entry.SetBoolField("isHidden", Actor.IsHidden());
		BrokenEntries.AddObject(Entry);
	}
}

FJsonObject Summary;
Summary.SetNumberField("totalMeshComponents", TotalMeshComponents);
Summary.SetNumberField("emptyStaticMeshActors", EmptyStaticMeshActors);
Summary.SetNumberField("brokenBlueprintMeshComponents", BrokenBlueprintMeshComponents);
Summary.SetArrayField("missingMeshEntries", BrokenEntries);

Log(f"StaticMesh audit: {EmptyStaticMeshActors} empty StaticMeshActors, {BrokenBlueprintMeshComponents} broken BP mesh components.");
CodeMode::SetResultJson(Summary.SaveToString(false));
/** @end */
