/**
 * @version v1
 * @summary Audits Nanite-enabled static meshes assigned masked materials that bypass fixed-function rasterization and cause programmable overdraw.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-nanite-masked-material-overdraw-risk
 */
/**
 * @begin check-nanite-masked-material-overdraw-risk
 * @summary Scans Nanite static meshes in /Game and flags high-density meshes using BLEND_Masked materials outside approved foliage folders.
 * @topic CodeMode
 */
int32 HighDensityTriThreshold = 25000;
TArray<FAssetData> MeshAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(FName("/Script/Engine"), FName("StaticMesh")), MeshAssets);

FJsonArray MaskedNaniteOffenders;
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
	int32 MatCount = StaticMesh.GetStaticMaterials().Num();
	int32 MaskedSlotCount = 0;
	FString FirstMaskedMat = "None";

	for (int32 SlotIdx = 0; SlotIdx < MatCount; ++SlotIdx)
	{
		UMaterialInterface MatInterface = StaticMesh.GetMaterial(SlotIdx);
		if (MatInterface == nullptr)
		{
			continue;
		}
		if (MaterialAudit::GetEffectiveBlendMode(MatInterface) == EBlendMode::BLEND_Masked)
		{
			MaskedSlotCount += 1;
			if (FirstMaskedMat == "None")
			{
				FirstMaskedMat = MatInterface.GetPathName();
			}
		}
	}

	if (MaskedSlotCount > 0)
	{
		bool bIsFoliagePath = PackageStr.Contains("/Foliage/") || PackageStr.Contains("/Vegetation/");
		int32 Lod0Tris = MeshAudit::GetSourceTriangleCount(StaticMesh, 0);
		if (!bIsFoliagePath || Lod0Tris >= HighDensityTriThreshold)
		{
			FJsonObject Entry;
			Entry.SetStringField("meshPath", StaticMesh.GetPathName());
			Entry.SetNumberField("lod0Triangles", Lod0Tris);
			Entry.SetNumberField("maskedSlotCount", MaskedSlotCount);
			Entry.SetStringField("sampleMaskedMaterial", FirstMaskedMat);
			Entry.SetBoolField("isFoliagePath", bIsFoliagePath);
			MaskedNaniteOffenders.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("naniteMeshesInspected", NaniteMeshCount);
Report.SetNumberField("maskedNaniteOffenderCount", MaskedNaniteOffenders.Num());
Report.SetArrayField("offenders", MaskedNaniteOffenders);

if (MaskedNaniteOffenders.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} Nanite meshes with masked materials risking programmable rasterizer overdraw.", MaskedNaniteOffenders.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Nanite meshes passed the masked material overdraw audit.", NaniteMeshCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
