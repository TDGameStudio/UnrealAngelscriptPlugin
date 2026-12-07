/**
 * @version v1
 * @summary Audits MaterialInstanceConstant texture parameter overrides for Virtual Texture versus standard sampler type mismatches that break cooking.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-material-vt-sampler-mismatch
 */
/**
 * @begin check-material-vt-sampler-mismatch
 * @summary Cross-checks MaterialInstanceConstant texture parameters against parent UMaterial sampler types to detect VT vs non-VT mismatches.
 * @topic CodeMode
 */
TArray<FAssetData> MatInstAssets;
IAssetRegistry::GetAssetsByClass(FTopLevelAssetPath(n"/Script/Engine", n"MaterialInstanceConstant"), MatInstAssets);

FJsonArray SamplerMismatches;
int32 InspectedInstances = 0;

for (int32 Index = 0; Index < MatInstAssets.Num(); ++Index)
{
	FString PackageStr = f"{MatInstAssets[Index].PackageName}";
	if (!PackageStr.StartsWith("/Game/"))
	{
		continue;
	}

	UMaterialInstanceConstant MatInst = Cast<UMaterialInstanceConstant>(MatInstAssets[Index].GetAsset());
	if (MatInst == nullptr)
	{
		continue;
	}

	InspectedInstances += 1;
	TArray<FMaterialSamplerMismatch> Mismatches;
	MaterialAudit::FindVirtualTextureSamplerMismatches(MatInst, Mismatches);

	for (int32 MisIdx = 0; MisIdx < Mismatches.Num(); ++MisIdx)
	{
		FMaterialSamplerMismatch Mis = Mismatches[MisIdx];
		FJsonObject Entry;
		Entry.SetStringField("materialInstancePath", MatInst.GetPathName());
		Entry.SetStringField("parameterName", f"{Mis.ParameterName}");
		Entry.SetStringField("assignedTexturePath", Mis.TexturePath);
		Entry.SetBoolField("textureIsVirtual", Mis.bTextureIsVirtual);
		Entry.SetBoolField("samplerExpectsVirtual", Mis.bSamplerExpectsVirtual);
		SamplerMismatches.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedMaterialInstances", InspectedInstances);
Report.SetNumberField("samplerMismatchCount", SamplerMismatches.Num());
Report.SetArrayField("samplerMismatches", SamplerMismatches);

if (SamplerMismatches.Num() > 0)
{
	Warning(f"Found {SamplerMismatches.Num()} Virtual Texture sampler mismatches across {InspectedInstances} material instances.");
}
else
{
	Log(f"All {InspectedInstances} material instances matched their parent Virtual Texture sampler types.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
