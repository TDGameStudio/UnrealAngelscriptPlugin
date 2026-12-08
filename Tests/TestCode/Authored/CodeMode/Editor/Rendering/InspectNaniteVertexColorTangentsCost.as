/**
 * @version v1
 * @summary Audits Nanite static meshes for unnecessary explicit tangents and uniform vertex colors that inflate streaming cluster payload sizes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * inspect-nanite-vertex-color-tangents-cost
 */
/**
 * @begin inspect-nanite-vertex-color-tangents-cost
 * @summary Checks FMeshNaniteSettings bExplicitTangents and FMeshDescription vertex color variance on Nanite static meshes in /Game.
 * @topic CodeMode
 */
TArray<FAssetData> MeshAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("StaticMesh")), MeshAssets);

FJsonArray ExplicitTangentMeshes;
FJsonArray UniformVertexColorMeshes;
int32 NaniteMeshCount = 0;

for (int32 Index = 0; Index < MeshAssets.Num(); ++Index)
{
	FString PackageStr = FString::Format("{}", MeshAssets[Index].PackageName);
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UStaticMesh StaticMesh = Cast<UStaticMesh>(MeshAssets[Index].GetAsset());
	if (StaticMesh == nullptr)
	{
		continue;
	}

	FMeshNaniteAuditInfo NaniteInfo = MeshAudit::GetNaniteSettings(StaticMesh);
	if (!NaniteInfo.bEnabled)
	{
		continue;
	}

	NaniteMeshCount += 1;
	if (NaniteInfo.bExplicitTangents)
	{
		FJsonObject TanEntry;
		TanEntry.SetStringField("meshPath", StaticMesh.GetPathName());
		TanEntry.SetNumberField("lod0Triangles", MeshAudit::GetSourceTriangleCount(StaticMesh, 0));
		TanEntry.SetStringField("issue", "bExplicitTangents increases Nanite cluster streaming memory; verify anisotropic normal requirement.");
		ExplicitTangentMeshes.AddObject(TanEntry);
	}

	FMeshDescriptionAnalysis DescAnalysis = MeshAudit::AnalyzeMeshDescription(StaticMesh, 0);
	if (DescAnalysis.bHasVertexColors && DescAnalysis.bVertexColorsUniformWhite)
	{
		FJsonObject ColorEntry;
		ColorEntry.SetStringField("meshPath", StaticMesh.GetPathName());
		ColorEntry.SetNumberField("vertexCount", DescAnalysis.VertexCount);
		ColorEntry.SetStringField("issue", "Nanite mesh stores uniform white vertex colors; strip unused vertex color attribute.");
		UniformVertexColorMeshes.AddObject(ColorEntry);
	}
}

FJsonObject Report;
Report.SetNumberField("naniteMeshesInspected", NaniteMeshCount);
Report.SetNumberField("explicitTangentCount", ExplicitTangentMeshes.Num());
Report.SetNumberField("uniformVertexColorCount", UniformVertexColorMeshes.Num());
Report.SetArrayField("explicitTangentMeshes", ExplicitTangentMeshes);
Report.SetArrayField("uniformVertexColorMeshes", UniformVertexColorMeshes);

if (ExplicitTangentMeshes.Num() > 0 || UniformVertexColorMeshes.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Nanite attribute audit found {} explicit-tangent meshes and {} meshes with redundant white vertex colors.", ExplicitTangentMeshes.Num(), UniformVertexColorMeshes.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Nanite meshes have clean tangent and vertex color attribute payloads.", NaniteMeshCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
