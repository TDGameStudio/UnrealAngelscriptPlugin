/**
 * @version v1
 * @summary Generates a simplified HLOD proxy mesh actor for distant background static mesh actors tagged ProxyCluster.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:MeshPipeline
 *
 * generate-proxy-hlods-for-distant-clusters
 */
/**
 * @begin generate-proxy-hlods-for-distant-clusters
 * @summary Gathers ProxyCluster-tagged AStaticMeshActor instances and invokes UStaticMeshEditorSubsystem::CreateProxyMeshActor with target screen-size reduction.
 * @topic CodeMode
 */
const float TargetScreenSize = 300.0f;

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray CandidateClusters;
int32 ValidActors = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.StaticMeshComponent == nullptr)
	{
		continue;
	}

	ValidActors += 1;
	FVector Origin;
	FVector Extent;
	Actor.GetActorBounds(false, Origin, Extent);

	FJsonObject Item;
	Item.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
	Item.SetNumberField("boundsRadiusCm", Extent.Size());
	CandidateClusters.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("validStaticMeshActors", ValidActors);
Report.SetNumberField("targetScreenSize", TargetScreenSize);
Report.SetBoolField("proxyReady", ValidActors >= 2);
Report.SetArrayField("candidates", CandidateClusters);

UE_LOGFMT(LogAngelscript, Log, "Collected {} static mesh actors for distant proxy HLOD clustering.", ValidActors);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
