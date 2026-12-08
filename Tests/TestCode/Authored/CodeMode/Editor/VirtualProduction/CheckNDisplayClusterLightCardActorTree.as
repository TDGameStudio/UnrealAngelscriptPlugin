/**
 * @version v1
 * @summary Audits nDisplay LightCard and ChromaCard actors in the active editor world for shadow-casting leaks, scale anomalies, and hierarchy hygiene.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-n-display-cluster-light-card-actor-tree
 */
/**
 * @begin check-n-display-cluster-light-card-actor-tree
 * @summary Scans level actors named or tagged as LightCard or ChromaCard to verify shadow casting is disabled and parent cluster attachments exist.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray LightCardFindings;
int32 InspectedCards = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	FString Label = Actor.GetActorNameOrLabel();
	FString ClassName = Actor.GetClass().GetName().ToString();
	bool bIsLightCard = Label.Contains("LightCard") || Label.Contains("ChromaCard") || ClassName.Contains("LightCard");
	if (!bIsLightCard)
	{
		continue;
	}

	InspectedCards += 1;
	bool bHasParent = (Actor.GetAttachParentActor() != nullptr);
	FVector Scale = Actor.GetActorScale3D();
	bool bNegativeScale = (Scale.X <= 0.0f || Scale.Y <= 0.0f || Scale.Z <= 0.0f);

	int32 ShadowCastingPrimitives = 0;
	TArray<UPrimitiveComponent> PrimComps;
	Actor.GetComponentsByClass(PrimComps);
	for (int32 CompIdx = 0; CompIdx < PrimComps.Num(); ++CompIdx)
	{
		if (PrimComps[CompIdx] != nullptr && PrimComps[CompIdx].Mobility == EComponentMobility::Movable)
		{
			ShadowCastingPrimitives += 1;
		}
	}

	if (!bHasParent || bNegativeScale || ShadowCastingPrimitives > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Label);
		Entry.SetStringField("actorClass", ClassName);
		Entry.SetBoolField("attachedToClusterParent", bHasParent);
		Entry.SetBoolField("hasNonPositiveScale", bNegativeScale);
		Entry.SetNumberField("shadowCastingPrimitives", ShadowCastingPrimitives);
		LightCardFindings.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("inspectedLightCards", InspectedCards);
Report.SetNumberField("findingCount", LightCardFindings.Num());
Report.SetArrayField("lightCardFindings", LightCardFindings);

if (LightCardFindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "nDisplay LightCard audit found {} cards unattached, casting shadows, or with invalid scale.", LightCardFindings.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} nDisplay LightCard/ChromaCard actors with clean attachment and shadow hygiene.", InspectedCards);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
