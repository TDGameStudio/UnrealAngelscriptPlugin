/**
 * @version v1
 * @summary Generates decomposed convex hull simple collision on static meshes missing simple collision using GeometryScript.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * generate-convex-hull-collision-dynamic-meshes
 */
/**
 * @begin generate-convex-hull-collision-dynamic-meshes
 * @summary Copies StaticMesh assets without simple collision into UDynamicMesh and builds decomposed convex hulls capped at 8 hulls and 24 vertices per hull.
 * @topic CodeMode
 */
const int32 MaxHullsPerMesh = 8;
const int32 MaxVerticesPerHull = 24;

TArray<FAssetData> PropAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Props/Interactable"), PropAssets, true);

FGeometryScriptCopyMeshFromAssetOptions ReadOpts;
ReadOpts.bApplyBuildSettings = true;

FGeometryScriptMeshReadLOD ReadLod;
ReadLod.LODType = EGeometryScriptLODType::SourceModel;
ReadLod.LODIndex = 0;

FGeometryScriptCollisionFromMeshOptions CollisionOpts;
CollisionOpts.Method = EGeometryScriptCollisionGenerationMethod::ConvexHulls;
CollisionOpts.bAutoDetectSpheres = true;
CollisionOpts.bAutoDetectBoxes = true;
CollisionOpts.bAutoDetectCapsules = true;
CollisionOpts.MaxConvexHullsPerMesh = MaxHullsPerMesh;
CollisionOpts.MaxShapeCount = MaxHullsPerMesh;
CollisionOpts.bSimplifyHulls = true;
CollisionOpts.ConvexHullSimplifyFaceCount = MaxVerticesPerHull;

int32 GeneratedCount = 0;
int32 AlreadyHasCollisionCount = 0;
FJsonArray GeneratedEntries;

for (int32 Index = 0; Index < PropAssets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(PropAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	int32 ExistingPrimitives = UStaticMeshEditorSubsystem::Get().GetSimpleCollisionCount(StaticMesh);
	if (ExistingPrimitives > 0)
	{
		AlreadyHasCollisionCount += 1;
		continue;
	}

	UDynamicMesh WorkMesh = UGeometryScriptLibrary_CreateNewAssetFunctions::CreateTransientDynamicMesh();
	EGeometryScriptOutcomePins Outcome;
	UGeometryScriptLibrary_StaticMeshFunctions::CopyMeshFromStaticMesh(StaticMesh, WorkMesh, ReadOpts, ReadLod, Outcome);
	if (Outcome != EGeometryScriptOutcomePins::Success)
	{
		continue;
	}

	StaticMesh.Modify();
	UGeometryScriptLibrary_CollisionFunctions::SetStaticMeshCollisionFromMesh(WorkMesh, StaticMesh, CollisionOpts);
	int32 NewPrimitives = UStaticMeshEditorSubsystem::Get().GetSimpleCollisionCount(StaticMesh);

	GeneratedCount += 1;
	FJsonObject Entry;
	Entry.SetStringField("assetPath", StaticMesh.GetPathName());
	Entry.SetNumberField("generatedHullCount", NewPrimitives);
	Entry.SetNumberField("sourceTriangles", UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(WorkMesh));
	GeneratedEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", PropAssets.Num());
Report.SetNumberField("alreadyHasCollisionCount", AlreadyHasCollisionCount);
Report.SetNumberField("generatedCount", GeneratedCount);
Report.SetNumberField("maxHullsBudget", MaxHullsPerMesh);
Report.SetArrayField("generatedMeshes", GeneratedEntries);

UE_LOGFMT(LogAngelscript, Log, "Generated convex hull collision for {} interactable props ({} already had simple collision).", GeneratedCount, AlreadyHasCollisionCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
