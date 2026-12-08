/**
 * @version v1
 * @summary Detects open boundary loops on static meshes and fills small accidental holes while flagging large intentional openings.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * fill-open-boundary-holes-in-dynamic-meshes
 */
/**
 * @begin fill-open-boundary-holes-in-dynamic-meshes
 * @summary Copies scanned StaticMesh assets to UDynamicMesh, inspects open border loops, repairs holes below the edge-count cap, and reports remaining intentional openings.
 * @topic CodeMode
 */
const int32 MaxRepairableLoopEdges = 64;

TArray<FAssetData> AssetList;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment/Scanned"), AssetList, true);

FGeometryScriptCopyMeshFromAssetOptions ReadOpts;
ReadOpts.bApplyBuildSettings = true;

FGeometryScriptMeshReadLOD ReadLod;
ReadLod.LODType = EGeometryScriptLODType::SourceModel;
ReadLod.LODIndex = 0;

FGeometryScriptFillHolesOptions FillOpts;
FillOpts.FillMethod = EGeometryScriptFillHolesMethod::Automatic;

int32 RepairedMeshCount = 0;
int32 RemainingOpenMeshCount = 0;
FJsonArray AuditEntries;

for (int32 Index = 0; Index < AssetList.Num(); ++Index)
{
	UStaticMesh MeshAsset = Cast<UStaticMesh>(AssetList[Index].GetAsset());
	if (MeshAsset == nullptr)
	{
		continue;
	}

	UDynamicMesh WorkMesh = UGeometryScriptLibrary_CreateNewAssetFunctions::CreateTransientDynamicMesh();
	EGeometryScriptOutcomePins Outcome;
	UGeometryScriptLibrary_StaticMeshFunctions::CopyMeshFromStaticMesh(MeshAsset, WorkMesh, ReadOpts, ReadLod, Outcome);
	if (Outcome != EGeometryScriptOutcomePins::Success)
	{
		continue;
	}

	int32 InitialLoops = UGeometryScriptLibrary_MeshQueryFunctions::GetNumOpenBorderLoops(WorkMesh);
	if (InitialLoops == 0)
	{
		continue;
	}

	int32 InitialEdges = UGeometryScriptLibrary_MeshQueryFunctions::GetNumOpenBorderEdges(WorkMesh);
	int32 FilledCount = 0;
	int32 FailedCount = 0;

	if (InitialEdges <= MaxRepairableLoopEdges * InitialLoops)
	{
		UGeometryScriptLibrary_MeshRepairFunctions::FillAllMeshHoles(WorkMesh, FillOpts, FilledCount, FailedCount);
	}

	int32 RemainingLoops = UGeometryScriptLibrary_MeshQueryFunctions::GetNumOpenBorderLoops(WorkMesh);
	if (FilledCount > 0)
	{
		RepairedMeshCount += 1;
	}
	if (RemainingLoops > 0)
	{
		RemainingOpenMeshCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "{} retains {} open boundary loops after hole-fill pass.", MeshAsset.GetName(), RemainingLoops);
	}

	FJsonObject Entry;
	Entry.SetStringField("assetPath", MeshAsset.GetPathName());
	Entry.SetNumberField("initialOpenLoops", InitialLoops);
	Entry.SetNumberField("initialOpenEdges", InitialEdges);
	Entry.SetNumberField("holesFilled", FilledCount);
	Entry.SetNumberField("remainingOpenLoops", RemainingLoops);
	AuditEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("scannedAssets", AssetList.Num());
Report.SetNumberField("repairedMeshCount", RepairedMeshCount);
Report.SetNumberField("remainingOpenMeshCount", RemainingOpenMeshCount);
Report.SetArrayField("meshResults", AuditEntries);

UE_LOGFMT(LogAngelscript, Log, "Filled open boundary holes on {} meshes ({} still have large open boundaries).", RepairedMeshCount, RemainingOpenMeshCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
