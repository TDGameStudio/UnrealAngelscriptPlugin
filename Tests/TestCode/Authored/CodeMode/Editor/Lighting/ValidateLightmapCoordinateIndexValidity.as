/**
 * @version v1
 * @summary Validates lightmap UV channel indices and detects overlapping or out-of-bounds lightmap UVs on level static meshes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * validate-lightmap-coordinate-index-validity
 */
/**
 * @begin validate-lightmap-coordinate-index-validity
 * @summary Inspects each unique static UStaticMesh placed in the level via FMeshDescription for missing UV channels, out-of-range UVs, and chart overlaps.
 * @topic CodeMode
 */
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

TSet<FString> CheckedMeshPaths;
int32 UniqueMeshesChecked = 0;
int32 InvalidChannelCount = 0;
int32 OverlappingUVCount = 0;
int32 OutOfBoundsUVCount = 0;
FJsonArray BrokenMeshes;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.StaticMeshComponent == nullptr)
	{
		continue;
	}
	if (Actor.StaticMeshComponent.Mobility != EComponentMobility::Static)
	{
		continue;
	}

	UStaticMesh Mesh = Actor.StaticMeshComponent.StaticMesh;
	if (Mesh == nullptr)
	{
		continue;
	}

	FString MeshPath = Mesh.GetPathName();
	if (CheckedMeshPaths.Contains(MeshPath))
	{
		continue;
	}
	CheckedMeshPaths.Add(MeshPath);
	UniqueMeshesChecked += 1;

	int32 LightmapUVIndex = MeshAudit::GetLightMapCoordinateIndex(Mesh);
	int32 NumUVChannels = MeshAudit::GetNumUVChannels(Mesh, 0);
	bool bInvalidChannel = LightmapUVIndex < 0 || LightmapUVIndex >= NumUVChannels;
	float OverlapRatio = 0.0f;
	int32 OutOfUnitSquareVerts = 0;

	if (bInvalidChannel)
	{
		InvalidChannelCount += 1;
	}
	else
	{
		OverlapRatio = MeshAudit::AnalyzeLightmapUVOverlapRatio(Mesh, 0, LightmapUVIndex);
		OutOfUnitSquareVerts = MeshAudit::CountOutOfBoundsUVVertices(Mesh, 0, LightmapUVIndex);
		if (OverlapRatio > 0.01f)
		{
			OverlappingUVCount += 1;
		}
		if (OutOfUnitSquareVerts > 0)
		{
			OutOfBoundsUVCount += 1;
		}
	}

	if (bInvalidChannel || OverlapRatio > 0.01f || OutOfUnitSquareVerts > 0)
	{
		FJsonObject Item;
		Item.SetStringField("meshPath", MeshPath);
		Item.SetNumberField("lightmapUVIndex", LightmapUVIndex);
		Item.SetNumberField("numUVChannels", NumUVChannels);
		Item.SetBoolField("invalidChannel", bInvalidChannel);
		Item.SetNumberField("overlapRatio", OverlapRatio);
		Item.SetNumberField("outOfBoundsUVVerts", OutOfUnitSquareVerts);
		BrokenMeshes.AddObject(Item);
	}
}

if (BrokenMeshes.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Lightmap UV audit found {} meshes with broken or overlapping lightmap UVs out of {}.", BrokenMeshes.Num(), UniqueMeshesChecked);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} unique static meshes have valid non-overlapping lightmap UV channels.", UniqueMeshesChecked);
}

FJsonObject Report;
Report.SetNumberField("uniqueMeshesChecked", UniqueMeshesChecked);
Report.SetNumberField("invalidChannelCount", InvalidChannelCount);
Report.SetNumberField("overlappingUVCount", OverlappingUVCount);
Report.SetNumberField("outOfBoundsUVCount", OutOfBoundsUVCount);
Report.SetArrayField("brokenMeshes", BrokenMeshes);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
