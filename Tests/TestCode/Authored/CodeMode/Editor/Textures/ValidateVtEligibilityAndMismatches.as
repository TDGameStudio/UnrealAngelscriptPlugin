/**
 * @version v1
 * @summary Identifies 4K+ textures missing VirtualTextureStreaming and detects Virtual Textures referenced by incompatible regular samplers.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * validate-vt-eligibility-and-mismatches
 */
/**
 * @begin validate-vt-eligibility-and-mismatches
 * @summary Audits UTexture2D VirtualTextureStreaming flags against resolution thresholds (>= 4096) and flags VT sampler type mismatches.
 * @topic CodeMode
 */
int32 VtThresholdDimension = 4096;
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), TextureAssets, true);

FJsonArray MissingVtCandidates;
FJsonArray VtSamplerMismatches;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	int32 MaxDim = FMath::Max(Texture.GetSizeX(), Texture.GetSizeY());

	if (MaxDim >= VtThresholdDimension && !Texture.VirtualTextureStreaming)
	{
		FJsonObject Candidate;
		Candidate.SetStringField("texturePath", Texture.GetPathName());
		Candidate.SetNumberField("width", Texture.GetSizeX());
		Candidate.SetNumberField("height", Texture.GetSizeY());
		MissingVtCandidates.AddObject(Candidate);
	}
	else if (Texture.VirtualTextureStreaming)
	{
		int32 BadMaterialCount = TextureAudit::CountNonVtSamplerReferencers(Texture);
		if (BadMaterialCount > 0)
		{
			FJsonObject Mismatch;
			Mismatch.SetStringField("texturePath", Texture.GetPathName());
			Mismatch.SetNumberField("incompatibleMaterialReferencers", BadMaterialCount);
			VtSamplerMismatches.AddObject(Mismatch);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedTextures", AuditedCount);
Report.SetNumberField("vtThresholdDimension", VtThresholdDimension);
Report.SetNumberField("missingVtCount", MissingVtCandidates.Num());
Report.SetNumberField("vtSamplerMismatchCount", VtSamplerMismatches.Num());
Report.SetArrayField("missingVtCandidates", MissingVtCandidates);
Report.SetArrayField("vtSamplerMismatches", VtSamplerMismatches);

UE_LOGFMT(LogAngelscript, Log, "VT audit across {} textures: {} 4K+ non-VT candidates, {} sampler mismatches.", AuditedCount, MissingVtCandidates.Num(), VtSamplerMismatches.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
