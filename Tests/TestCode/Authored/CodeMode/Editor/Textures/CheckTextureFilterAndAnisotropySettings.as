/**
 * @version v1
 * @summary Audits environment Texture2D Filter modes and LODBias overrides to flag unintended nearest-neighbor filtering or negative LOD bias.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * check-texture-filter-and-anisotropy-settings
 */
/**
 * @begin check-texture-filter-and-anisotropy-settings
 * @summary Scans environment UTexture2D assets for TF_Nearest filtering on PBR maps or negative LODBias overrides that bypass texture group budgets.
 * @topic CodeMode
 */
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Environment"), TextureAssets, true);

FJsonArray Violations;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr)
	{
		continue;
	}

	AuditedCount += 1;
	bool bNearestFilter = Texture.Filter == TextureFilter::TF_Nearest;
	bool bNegativeLodBias = Texture.LODBias < 0;

	if (bNearestFilter || bNegativeLodBias)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetStringField("filter", FString::Format("{}", Texture.Filter));
		Entry.SetNumberField("lodBias", Texture.LODBias);
		Entry.SetBoolField("hasNearestFilter", bNearestFilter);
		Entry.SetBoolField("hasNegativeLodBias", bNegativeLodBias);
		Violations.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedTextures", AuditedCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} environment textures using TF_Nearest or negative LODBias.", Violations.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} environment textures use approved filter and LODBias settings.", AuditedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
