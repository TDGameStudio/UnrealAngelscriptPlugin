/**
 * @summary Audits UBodySetup::CollisionTraceFlag for expensive CTF_UseComplexAsSimple misuse on high-triangle static meshes.
 * @topic CodeMode, EditorHost, Editor, Meshes, CodeModeEditor, Status:PendingBind, Fixture:EditorAssetSandbox, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:MeshDescription
 */

/**
 * @begin check-complex-as-simple-collision-misuse
 * @summary Scans static meshes for ECollisionTraceFlag::CTF_UseComplexAsSimple paired with high LOD0 triangle counts or missing simple primitives.
 * @topic CodeMode
 */
TArray<FAssetData> Assets;
IAssetRegistry::GetAssetsByPath(FName("/Game"), Assets, true);

int32 TriangleThreshold = 4000;
FJsonArray Offenders;
int32 ComplexAsSimpleCount = 0;

for (int32 Index = 0; Index < Assets.Num(); ++Index)
{
	UStaticMesh StaticMesh = Cast<UStaticMesh>(Assets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	UBodySetup BodySetup = StaticMesh.GetBodySetup();
	if (BodySetup == nullptr)
	{
		continue;
	}

	if (BodySetup.CollisionTraceFlag != ECollisionTraceFlag::CTF_UseComplexAsSimple)
	{
		continue;
	}

	ComplexAsSimpleCount += 1;
	int32 SimpleElemCount = BodySetup.AggGeom.GetElementCount();
	int32 Lod0Triangles = StaticMesh.GetNumTriangles(0);

	if (Lod0Triangles >= TriangleThreshold || SimpleElemCount > 0)
	{
		FJsonObject Item;
		Item.SetStringField("asset", StaticMesh.GetPathName());
		Item.SetNumberField("lod0Triangles", Lod0Triangles);
		Item.SetNumberField("unusedSimplePrimitives", SimpleElemCount);
		Item.SetBoolField("exceedsTriangleBudget", Lod0Triangles >= TriangleThreshold);
		Offenders.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("complexAsSimpleTotal", ComplexAsSimpleCount);
Report.SetNumberField("triangleThreshold", TriangleThreshold);
Report.SetNumberField("offenderCount", Offenders.Num());
Report.SetArrayField("offenders", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Found {} CTF_UseComplexAsSimple meshes; flagged {} high-poly or redundant-simple offenders.", ComplexAsSimpleCount, Offenders.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
