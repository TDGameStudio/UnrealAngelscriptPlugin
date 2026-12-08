/**
 * @version v1
 * @summary Detects high-poly opaque static meshes placed in the active level that have Nanite disabled and should be evaluated for Nanite conversion.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * detect-non-nanite-high-poly-meshes-in-level
 */
/**
 * @begin detect-non-nanite-high-poly-meshes-in-level
 * @summary Scans level static mesh actors for non-Nanite assets exceeding 15,000 LOD0 triangles with purely opaque materials.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

int32 TriangleConversionThreshold = 15000;
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

TMap<FString, int32> InstanceCountsByMesh;
TArray<UStaticMesh> CandidateMeshes;
TArray<int32> CandidateTriCounts;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.IsHidden() || Actor.StaticMeshComponent == nullptr)
	{
		continue;
	}

	UStaticMesh StaticMesh = Actor.StaticMeshComponent.StaticMesh;
	if (StaticMesh == nullptr)
	{
		continue;
	}

	FString MeshPath = StaticMesh.GetPathName();
	if (InstanceCountsByMesh.Contains(MeshPath))
	{
		InstanceCountsByMesh[MeshPath] = InstanceCountsByMesh[MeshPath] + 1;
		continue;
	}
	InstanceCountsByMesh.Add(MeshPath, 1);

	if (MeshAudit::IsNaniteEnabled(StaticMesh))
	{
		continue;
	}

	int32 Lod0Tris = MeshAudit::GetSourceTriangleCount(StaticMesh, 0);
	if (Lod0Tris < TriangleConversionThreshold)
	{
		continue;
	}

	bool bAllOpaque = true;
	int32 MatCount = StaticMesh.GetStaticMaterials().Num();
	for (int32 SlotIdx = 0; SlotIdx < MatCount; ++SlotIdx)
	{
		UMaterialInterface MatInterface = StaticMesh.GetMaterial(SlotIdx);
		if (MatInterface != nullptr && MaterialAudit::GetEffectiveBlendMode(MatInterface) != EBlendMode::BLEND_Opaque)
		{
			bAllOpaque = false;
			break;
		}
	}

	if (bAllOpaque)
	{
		CandidateMeshes.Add(StaticMesh);
		CandidateTriCounts.Add(Lod0Tris);
	}
}

FJsonArray ConversionCandidates;
for (int32 Index = 0; Index < CandidateMeshes.Num(); ++Index)
{
	FString MeshPath = CandidateMeshes[Index].GetPathName();
	int32 Instances = InstanceCountsByMesh[MeshPath];

	FJsonObject Entry;
	Entry.SetStringField("meshPath", MeshPath);
	Entry.SetNumberField("lod0Triangles", CandidateTriCounts[Index]);
	Entry.SetNumberField("levelInstanceCount", Instances);
	Entry.SetNumberField("totalSceneTriangles", CandidateTriCounts[Index] * Instances);
	ConversionCandidates.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("uniqueLevelMeshes", InstanceCountsByMesh.Num());
Report.SetNumberField("triangleThreshold", TriangleConversionThreshold);
Report.SetNumberField("naniteCandidateCount", ConversionCandidates.Num());
Report.SetArrayField("conversionCandidates", ConversionCandidates);

if (ConversionCandidates.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Identified {} high-poly opaque non-Nanite static meshes in {}.", ConversionCandidates.Num(), World.GetName());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No high-poly opaque non-Nanite conversion candidates found in {}.", World.GetName());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
