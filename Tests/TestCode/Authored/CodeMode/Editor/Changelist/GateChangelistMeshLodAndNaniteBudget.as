/**
 * @version v1
 * @summary Audits active changelist StaticMeshes for LOD chain completeness, triangle reduction ratios, and Nanite fallback budgets.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:MeshDescription
 * @topic Cap:ClangAutoBind
 *
 * gate-changelist-mesh-lod-and-nanite-budget
 */
/**
 * @begin gate-changelist-mesh-lod-and-nanite-budget
 * @summary Checks LOD0 triangle counts, minimum LOD chain depth, and Nanite fallback relative error on modified changelist StaticMeshes.
 * @topic CodeMode
 */
UStaticMeshEditorSubsystem MeshSubsystem = UStaticMeshEditorSubsystem::Get();
TArray<FString> ChangelistFiles;
SourceControl::GetActiveChangelistFiles(ChangelistFiles);

int32 AuditedMeshes = 0;
int32 NaniteMeshCount = 0;
int32 NonNaniteHighPolyThreshold = 15000;
float MaxNaniteFallbackError = 2.0f;
FJsonArray Violations;

for (int32 FileIdx = 0; FileIdx < ChangelistFiles.Num(); ++FileIdx)
{
	FString PackageName;
	if (!FPackageName::TryConvertFilenameToLongPackageName(ChangelistFiles[FileIdx], PackageName))
	{
		continue;
	}

	TArray<FAssetData> Assets;
	IAssetRegistry::GetAssetsByPackageName(FName(PackageName), Assets);
	for (int32 AssetIdx = 0; AssetIdx < Assets.Num(); ++AssetIdx)
	{
		if (FString::Format("{}", Assets[AssetIdx].AssetClassPath.AssetName) != "StaticMesh")
		{
			continue;
		}

		UStaticMesh Mesh = Cast<UStaticMesh>(Assets[AssetIdx].GetAsset());
		if (Mesh == nullptr)
		{
			continue;
		}

		AuditedMeshes += 1;
		int32 LodCount = MeshSubsystem.GetLodCount(Mesh);
		int32 Lod0Tris = MeshSubsystem.GetNumberTriangles(Mesh, 0);
		FMeshNaniteSettings NaniteCfg = MeshSubsystem.GetNaniteSettings(Mesh);

		FJsonArray Problems;
		if (NaniteCfg.bEnabled)
		{
			NaniteMeshCount += 1;
			if (NaniteCfg.FallbackRelativeError > MaxNaniteFallbackError)
			{
				Problems.AddString(FString::Format("Nanite fallback relative error {} exceeds {}", NaniteCfg.FallbackRelativeError, MaxNaniteFallbackError));
			}
			if (NaniteCfg.FallbackPercentTriangles > 0.25f && Lod0Tris > 50000)
			{
				Problems.AddString(FString::Format("High-poly Nanite mesh keeps {}% fallback triangles", NaniteCfg.FallbackPercentTriangles * 100.0f));
			}
		}
		else
		{
			if (Lod0Tris >= NonNaniteHighPolyThreshold && LodCount < 3)
			{
				Problems.AddString(FString::Format("Non-Nanite mesh with {} LOD0 tris only has {} LODs (need >= 3)", Lod0Tris, LodCount));
			}
			if (LodCount >= 2)
			{
				int32 LastLodTris = MeshSubsystem.GetNumberTriangles(Mesh, LodCount - 1);
				if (Lod0Tris > 0 && float(LastLodTris) / float(Lod0Tris) > 0.35f)
				{
					Problems.AddString(FString::Format("Lowest LOD ({} tris) fails 65% triangle reduction from LOD0 ({} tris)", LastLodTris, Lod0Tris));
				}
			}
		}

		if (Problems.Num() > 0)
		{
			FJsonObject Entry;
			Entry.SetStringField("packageName", PackageName);
			Entry.SetNumberField("lodCount", LodCount);
			Entry.SetNumberField("lod0Triangles", Lod0Tris);
			Entry.SetBoolField("naniteEnabled", NaniteCfg.bEnabled);
			Entry.SetArrayField("problems", Problems);
			Violations.AddObject(Entry);
		}
	}
}

bool bGatePassed = Violations.Num() == 0;
FJsonObject Report;
Report.SetBoolField("gatePassed", bGatePassed);
Report.SetNumberField("auditedMeshes", AuditedMeshes);
Report.SetNumberField("naniteMeshCount", NaniteMeshCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (!bGatePassed)
{
	UE_LOGFMT(LogAngelscript, Warning, "Changelist StaticMesh LOD/Nanite gate flagged {} meshes out of {}.", Violations.Num(), AuditedMeshes);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Changelist StaticMesh LOD/Nanite gate passed ({} checked, {} Nanite).", AuditedMeshes, NaniteMeshCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
