/**
 * @version v1
 * @summary Generates a simplified HLOD proxy mesh actor for distant background static mesh actors tagged ProxyCluster.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:MeshPipeline
 *
 * generate-proxy-hlods-for-distant-clusters
 */
/**
 * @begin generate-proxy-hlods-for-distant-clusters
 * @summary Gathers ProxyCluster-tagged AStaticMeshActor instances and invokes UStaticMeshEditorSubsystem::CreateProxyMeshActor with target screen-size reduction.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
if (MeshSubsystem == nullptr)
{
	Throw("UStaticMeshEditorSubsystem is unavailable.");
}

TArray<AActor> TaggedActors;
GetAllActorsOfClassWithTag(n"ProxyCluster", TaggedActors);

TArray<AStaticMeshActor> ClusterActors;
for (int32 Index = 0; Index < TaggedActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = Cast<AStaticMeshActor>(TaggedActors[Index]);
	if (MeshActor != nullptr)
	{
		ClusterActors.Add(MeshActor);
	}
}

if (ClusterActors.Num() == 0)
{
	Throw("No AStaticMeshActor instances tagged ProxyCluster were found in the current world.");
}

FCreateProxyMeshActorOptions ProxyOptions;
ProxyOptions.bSpawnMergedActor = true;
ProxyOptions.BasePackageName = "/Game/Environment/HLOD/SM_DistantClusterProxy";
ProxyOptions.MeshProxySettings.ScreenSize = 250;
ProxyOptions.MeshProxySettings.bCreateCollision = false;
ProxyOptions.MeshProxySettings.bRecalculateNormals = true;
ProxyOptions.MeshProxySettings.HardAngleThreshold = 80.0;

AStaticMeshActor ProxyActor = nullptr;
bool bCreated = MeshSubsystem.CreateProxyMeshActor(ClusterActors, ProxyOptions, ProxyActor);

FJsonObject Report;
Report.SetNumberField("clusterActorCount", ClusterActors.Num());
Report.SetBoolField("proxyCreated", bCreated);
Report.SetNumberField("targetScreenSize", ProxyOptions.MeshProxySettings.ScreenSize);
if (ProxyActor != nullptr)
{
	Report.SetStringField("proxyActorLabel", ProxyActor.GetActorNameOrLabel());
}

Log(f"Generated HLOD proxy mesh from {ClusterActors.Num()} cluster actors (created={bCreated}).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
