/**
 * @version v1
 * @summary Performs GeometryScript boolean subtraction of tagged doorway and window cutter volumes from architectural wall meshes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:GeometryScript
 *
 * subtract-cutout-volumes-from-geometry
 */
/**
 * @begin subtract-cutout-volumes-from-geometry
 * @summary Matches overlapping ArchBase and ArchCutter dynamic mesh actors, executes ApplyMeshBoolean Subtract with hole repair, and verifies watertight results.
 * @topic CodeMode
 */
TArray<AActor> BaseActors;
GetAllActorsOfClassWithTag(FName("ArchBase"), BaseActors);

TArray<AActor> CutterActors;
GetAllActorsOfClassWithTag(FName("ArchCutter"), CutterActors);

FGeometryScriptMeshBooleanOptions BoolOpts;
BoolOpts.bFillHoles = true;
BoolOpts.bSimplifyOutput = true;
BoolOpts.SimplifyPlanarTolerance = 0.01;

int32 CutsApplied = 0;
int32 OpenSeamWarnings = 0;
FJsonArray CutResults;

for (int32 BaseIdx = 0; BaseIdx < BaseActors.Num(); ++BaseIdx)
{
	AActor BaseActor = BaseActors[BaseIdx];
	if (BaseActor == nullptr)
	{
		continue;
	}

	UDynamicMeshComponent BaseComp = BaseActor.GetComponentByClass(UDynamicMeshComponent::StaticClass());
	if (BaseComp == nullptr || BaseComp.GetDynamicMesh() == nullptr)
	{
		continue;
	}

	FBox BaseBounds = BaseComp.GetBounds().GetBox();
	FTransform BaseTransform = BaseComp.GetComponentTransform();
	int32 AppliedToThisBase = 0;

	for (int32 CutIdx = 0; CutIdx < CutterActors.Num(); ++CutIdx)
	{
		AActor CutterActor = CutterActors[CutIdx];
		if (CutterActor == nullptr)
		{
			continue;
		}

		UDynamicMeshComponent CutterComp = CutterActor.GetComponentByClass(UDynamicMeshComponent::StaticClass());
		if (CutterComp == nullptr || CutterComp.GetDynamicMesh() == nullptr)
		{
			continue;
		}

		FBox CutterBounds = CutterComp.GetBounds().GetBox();
		if (!BaseBounds.Intersect(CutterBounds))
		{
			continue;
		}

		BaseActor.Modify();
		UGeometryScriptLibrary_MeshBooleanFunctions::ApplyMeshBoolean(
			BaseComp.GetDynamicMesh(),
			BaseTransform,
			CutterComp.GetDynamicMesh(),
			CutterComp.GetComponentTransform(),
			EGeometryScriptBooleanOperation::Subtract,
			BoolOpts
		);

		AppliedToThisBase += 1;
		CutsApplied += 1;
	}

	if (AppliedToThisBase > 0)
	{
		int32 OpenBorders = UGeometryScriptLibrary_MeshQueryFunctions::GetNumOpenBorderLoops(BaseComp.GetDynamicMesh());
		if (OpenBorders > 0)
		{
			OpenSeamWarnings += 1;
			UE_LOGFMT(LogAngelscript, Warning, "{} has {} open border loops after boolean cutout.", BaseActor.GetActorNameOrLabel(), OpenBorders);
		}

		BaseComp.NotifyMeshUpdated();

		FJsonObject Entry;
		Entry.SetStringField("baseActor", BaseActor.GetActorNameOrLabel());
		Entry.SetNumberField("cuttersApplied", AppliedToThisBase);
		Entry.SetNumberField("remainingOpenBorders", OpenBorders);
		Entry.SetNumberField("resultTriangles", UGeometryScriptLibrary_MeshQueryFunctions::GetTriangleCount(BaseComp.GetDynamicMesh()));
		CutResults.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("baseActorCount", BaseActors.Num());
Report.SetNumberField("cutterActorCount", CutterActors.Num());
Report.SetNumberField("totalCutsApplied", CutsApplied);
Report.SetNumberField("openSeamWarnings", OpenSeamWarnings);
Report.SetArrayField("cutResults", CutResults);

UE_LOGFMT(LogAngelscript, Log, "Executed {} architectural boolean cutouts across {} walls ({} open-seam warnings).", CutsApplied, CutResults.Num(), OpenSeamWarnings);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
