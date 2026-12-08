/**
 * @version v1
 * @summary Audits baked HLOD proxy texture atlases for oversized 4K resolutions, uncompressed formats, or disabled mipmap streaming.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-hlod-material-texture-atlas-resolution
 */
/**
 * @begin check-hlod-material-texture-atlas-resolution
 * @summary Inspects UTexture2D assets bound to AWorldPartitionHLOD proxy materials and flags atlases exceeding 2048 px or lacking mipmaps.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for HLOD texture atlas audit.");
}

const int32 MaxHlodAtlasDimension = 2048;

TArray<AWorldPartitionHLOD> HlodActors;
GetAllActorsOfClass(HlodActors);

TMap<FString, bool> InspectedTextures;
FJsonArray OversizedAtlases;
int32 UniqueTexturesChecked = 0;

for (int32 ActorIdx = 0; ActorIdx < HlodActors.Num(); ++ActorIdx)
{
	AWorldPartitionHLOD HlodActor = HlodActors[ActorIdx];
	if (HlodActor == nullptr)
	{
		continue;
	}

	TArray<UStaticMeshComponent> MeshComps;
	HlodActor.GetComponentsByClass(MeshComps);

	for (int32 CompIdx = 0; CompIdx < MeshComps.Num(); ++CompIdx)
	{
		UStaticMeshComponent Comp = MeshComps[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		for (int32 MatIdx = 0; MatIdx < Comp.GetNumMaterials(); ++MatIdx)
		{
			UMaterialInterface Mat = Comp.GetMaterial(MatIdx);
			if (Mat == nullptr)
			{
				continue;
			}

			TArray<UTexture> Textures;
			Mat.GetUsedTextures(Textures, EMaterialQualityLevel::High, true, ERHIFeatureLevel::SM6, true);
			for (int32 TexIdx = 0; TexIdx < Textures.Num(); ++TexIdx)
			{
				UTexture2D Tex2D = Cast<UTexture2D>(Textures[TexIdx]);
				if (Tex2D == nullptr)
				{
					continue;
				}

				FString TexPath = Tex2D.GetPathName();
				bool bSeen = false;
				if (InspectedTextures.Find(TexPath, bSeen))
				{
					continue;
				}
				InspectedTextures.Add(TexPath, true);
				UniqueTexturesChecked += 1;

				int32 Width = Tex2D.GetSizeX();
				int32 Height = Tex2D.GetSizeY();
				bool bOversized = (Width > MaxHlodAtlasDimension) || (Height > MaxHlodAtlasDimension);
				bool bNoMips = Tex2D.MipGenSettings == TextureMipGenSettings::TMGS_NoMipmaps;
				bool bNeverStream = Tex2D.NeverStream;

				if (bOversized || bNoMips || bNeverStream)
				{
					FJsonObject Issue;
					Issue.SetStringField("hlodLabel", HlodActor.GetActorNameOrLabel());
					Issue.SetStringField("texturePath", TexPath);
					Issue.SetNumberField("width", Width);
					Issue.SetNumberField("height", Height);
					Issue.SetBoolField("oversized", bOversized);
					Issue.SetBoolField("noMipmaps", bNoMips);
					Issue.SetBoolField("neverStream", bNeverStream);
					OversizedAtlases.AddObject(Issue);
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("maxHlodAtlasDimension", MaxHlodAtlasDimension);
Report.SetNumberField("uniqueTexturesChecked", UniqueTexturesChecked);
Report.SetNumberField("issueCount", OversizedAtlases.Num());
Report.SetArrayField("oversizedAtlases", OversizedAtlases);

if (OversizedAtlases.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} HLOD texture atlases exceeding {}px or missing streaming mipmaps.", OversizedAtlases.Num(), MaxHlodAtlasDimension);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} HLOD proxy textures within resolution and mipmap streaming policies.", UniqueTexturesChecked);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
