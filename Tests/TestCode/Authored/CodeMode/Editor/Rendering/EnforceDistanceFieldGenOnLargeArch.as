/**
 * @version v1
 * @summary Enables Mesh Distance Field generation on large architectural static meshes in the active level that currently omit SDF data.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * enforce-distance-field-gen-on-large-arch
 */
/**
 * @begin enforce-distance-field-gen-on-large-arch
 * @summary Scans placed static meshes with bounds radius above 300 cm, enables bGenerateMeshDistanceField on missing assets, and triggers mesh rebuild.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

float32 ArchitectureRadiusThresholdCm = 300.0f;
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

TMap<FString, int32> ProcessedMeshPaths;
FJsonArray UpdatedMeshes;
int32 InspectedActors = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = MeshActors[Index];
	if (MeshActor == nullptr)
	{
		continue;
	}

	UStaticMeshComponent MeshComp = MeshActor.StaticMeshComponent;
	if (MeshComp == nullptr || MeshComp.StaticMesh == nullptr)
	{
		continue;
	}

	InspectedActors += 1;
	UStaticMesh StaticMesh = MeshComp.StaticMesh;
	FString MeshPath = StaticMesh.GetPathName();
	if (ProcessedMeshPaths.Contains(MeshPath))
	{
		continue;
	}
	ProcessedMeshPaths.Add(MeshPath, 1);

	float32 WorldRadius = MeshComp.Bounds.SphereRadius;
	if (WorldRadius < ArchitectureRadiusThresholdCm)
	{
		continue;
	}

	FMeshSourceModelSettings SourceSettings = MeshAudit::GetSourceModelSettings(StaticMesh, 0);
	if (!SourceSettings.bGenerateMeshDistanceField)
	{
		StaticMesh.Modify();
		SourceSettings.bGenerateMeshDistanceField = true;
		if (SourceSettings.DistanceFieldResolutionScale <= 0.0f)
		{
			SourceSettings.DistanceFieldResolutionScale = 1.0f;
		}
		MeshAudit::SetSourceModelSettings(StaticMesh, 0, SourceSettings);
		MeshAudit::BuildStaticMesh(StaticMesh, false);

		FJsonObject Entry;
		Entry.SetStringField("meshPath", MeshPath);
		Entry.SetStringField("sampleActor", MeshActor.GetActorNameOrLabel());
		Entry.SetNumberField("worldBoundsRadiusCm", WorldRadius);
		Entry.SetNumberField("appliedSdfScale", SourceSettings.DistanceFieldResolutionScale);
		UpdatedMeshes.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedActors", InspectedActors);
Report.SetNumberField("uniqueMeshesChecked", ProcessedMeshPaths.Num());
Report.SetNumberField("updatedMeshCount", UpdatedMeshes.Num());
Report.SetArrayField("updatedMeshes", UpdatedMeshes);

UE_LOGFMT(LogAngelscript, Log, "Enabled Mesh Distance Field generation on {} large architectural static meshes.", UpdatedMeshes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
