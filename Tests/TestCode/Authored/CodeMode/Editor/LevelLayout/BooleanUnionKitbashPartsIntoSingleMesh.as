/**
 * @version v1
 * @summary Merges attached modular kitbash child static meshes into a single watertight dynamic mesh via boolean union and self-union cleanup.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * boolean-union-kitbash-parts-into-single-mesh
 */
/**
 * @begin boolean-union-kitbash-parts-into-single-mesh
 * @summary Collects StaticMeshComponents under tagged KitbashAssembly roots, appends and unions them into a single UDynamicMesh, and removes hidden interior triangles.
 * @topic CodeMode
 */
TArray<AActor> AssemblyRoots;
GetAllActorsOfClassWithTag(FName("KitbashAssembly"), AssemblyRoots);

FGeometryScriptCopyMeshFromAssetOptions CopyOpts;
CopyOpts.bApplyBuildSettings = true;

FGeometryScriptMeshReadLOD ReadLod;
ReadLod.LODType = EGeometryScriptLODType::SourceModel;
ReadLod.LODIndex = 0;

FGeometryScriptMeshSelfUnionOptions SelfUnionOpts;
SelfUnionOpts.bFillHoles = true;
SelfUnionOpts.bTrimFlaps = true;
SelfUnionOpts.bSimplifyOutput = true;
SelfUnionOpts.SimplifyPlanarTolerance = 0.02;

int32 MergedAssemblies = 0;
FJsonArray AssemblyReports;

for (int32 Index = 0; Index < AssemblyRoots.Num(); ++Index)
{
	AActor RootActor = AssemblyRoots[Index];
	if (RootActor == nullptr)
	{
		continue;
	}

	TArray<UStaticMeshComponent> PartComps;
	RootActor.GetComponentsByClass(PartComps);
	if (PartComps.Num() < 2)
	{
		continue;
	}

	UDynamicMesh CombinedMesh = UGeometryScriptLibrary_CreateNewAssetFunctions::CreateTransientDynamicMesh();
	FTransform RootInvTransform = RootActor.GetActorTransform().Inverse();
	int32 InputTriangles = 0;
	int32 ValidParts = 0;

	for (int32 PartIdx = 0; PartIdx < PartComps.Num(); ++PartIdx)
	{
		UStaticMeshComponent PartComp = PartComps[PartIdx];
		if (PartComp == nullptr || PartComp.StaticMesh == nullptr)
		{
			continue;
		}

		UDynamicMesh TempPart = UGeometryScriptLibrary_CreateNewAssetFunctions::CreateTransientDynamicMesh();
		EGeometryScriptOutcomePins Outcome;
		UGeometryScriptLibrary_StaticMeshFunctions::CopyMeshFromStaticMesh(PartComp.StaticMesh, TempPart, CopyOpts, ReadLod, Outcome);
		if (Outcome != EGeometryScriptOutcomePins::Success)
		{
			continue;
		}

		InputTriangles += UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(TempPart);
		FTransform RelativeXform = PartComp.GetComponentTransform() * RootInvTransform;
		UGeometryScriptLibrary_MeshBasicEditFunctions::AppendMesh(CombinedMesh, TempPart, RelativeXform);
		ValidParts += 1;
	}

	if (ValidParts < 2)
	{
		continue;
	}

	UGeometryScriptLibrary_MeshBooleanFunctions::ApplyMeshSelfUnion(CombinedMesh, SelfUnionOpts);
	int32 OutputTriangles = UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(CombinedMesh);
	int32 RemovedInteriorTris = InputTriangles - OutputTriangles;

	MergedAssemblies += 1;
	FJsonObject Entry;
	Entry.SetStringField("assembly", RootActor.GetActorNameOrLabel());
	Entry.SetNumberField("mergedPartCount", ValidParts);
	Entry.SetNumberField("inputTriangles", InputTriangles);
	Entry.SetNumberField("outputTriangles", OutputTriangles);
	Entry.SetNumberField("removedInteriorTriangles", RemovedInteriorTris);
	AssemblyReports.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("assemblyRootCount", AssemblyRoots.Num());
Report.SetNumberField("mergedAssemblyCount", MergedAssemblies);
Report.SetArrayField("assemblies", AssemblyReports);

UE_LOGFMT(LogAngelscript, Log, "Boolean-unioned {} modular kitbash assemblies and eliminated hidden interior geometry.", MergedAssemblies);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
