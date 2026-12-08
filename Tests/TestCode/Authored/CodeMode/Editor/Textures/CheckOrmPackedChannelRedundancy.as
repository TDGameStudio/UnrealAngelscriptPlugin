/**
 * @version v1
 * @summary Audits packed ORM textures channel-by-channel via FTextureSource::LockMipReadOnly to detect constant AO, constant Metallic, or duplicated channels.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:TexturePixelInspect
 *
 * check-orm-packed-channel-redundancy
 */
/**
 * @begin check-orm-packed-channel-redundancy
 * @summary Inspects R (Occlusion), G (Roughness), and B (Metallic) variance and correlation on _ORM textures to spot wasted packed channels.
 * @topic CodeMode
 */
TArray<FAssetData> TextureAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/Props"), TextureAssets, true);

FJsonArray RedundantOrms;
int32 AuditedOrmCount = 0;

for (int32 Index = 0; Index < TextureAssets.Num(); ++Index)
{
	UTexture2D Texture = Cast<UTexture2D>(TextureAssets[Index].GetAsset());
	if (Texture == nullptr)
	{
		continue;
	}

	FString Name = Texture.GetName();
	if (!Name.EndsWith("_ORM") && !Name.EndsWith("_RMA"))
	{
		continue;
	}

	AuditedOrmCount += 1;
	FTextureChannelStats Stats = TextureAudit::AnalyzeSourceChannels(Texture);
	bool bConstantAo = (Stats.MaxR - Stats.MinR) <= 2;
	bool bConstantRoughness = (Stats.MaxG - Stats.MinG) <= 2;
	bool bConstantMetallic = (Stats.MaxB - Stats.MinB) <= 2;
	bool bDuplicateChannels = Stats.bRedEqualsGreen || Stats.bGreenEqualsBlue || Stats.bRedEqualsBlue;

	if ((bConstantAo && bConstantMetallic) || bConstantRoughness || bDuplicateChannels)
	{
		FJsonObject Entry;
		Entry.SetStringField("texturePath", Texture.GetPathName());
		Entry.SetBoolField("constantRedOcclusion", bConstantAo);
		Entry.SetBoolField("constantGreenRoughness", bConstantRoughness);
		Entry.SetBoolField("constantBlueMetallic", bConstantMetallic);
		Entry.SetBoolField("hasDuplicateChannels", bDuplicateChannels);
		Entry.SetNumberField("width", Texture.GetSizeX());
		Entry.SetNumberField("height", Texture.GetSizeY());
		RedundantOrms.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedOrmTextures", AuditedOrmCount);
Report.SetNumberField("redundantCount", RedundantOrms.Num());
Report.SetArrayField("redundantOrms", RedundantOrms);

UE_LOGFMT(LogAngelscript, Log, "Audited {} ORM packed textures; flagged {} with constant or duplicated channels.", AuditedOrmCount, RedundantOrms.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
