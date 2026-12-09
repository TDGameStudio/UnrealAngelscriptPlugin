/**
 * @summary Audits Virtual Texture Lightmap CVar alignment and built lightmap texture streaming pools in the active level.
 * @topic CodeMode, EditorHost, Editor, Lighting, CodeModeEditor, Status:PendingBind, Fixture:EditorSceneLevel, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:LightingBake
 */

/**
 * @begin validate-vt-lightmap-streaming-compatibility
 * @summary Compares r.VirtualTexturedLightmaps against baked UMapBuildDataRegistry lightmap texture virtual-streaming flags to detect mismatched bakes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world for Virtual Texture lightmap audit.");
}

bool bVTLighmapsCVar = LightingBake::IsVirtualTexturedLightmapsEnabled();
ULevel PersistentLevel = World.GetPersistentLevel();
UMapBuildDataRegistry BuildData = LightingBake::GetLevelMapBuildData(PersistentLevel);

int32 TotalLightmapTextures = 0;
int32 VirtualStreamedCount = 0;
int32 NonVirtualCount = 0;
int64 TotalLightmapVRAMBytes = 0;
FJsonArray MismatchedTextures;

if (BuildData != nullptr)
{
	TArray<UTexture2D> LightmapTextures;
	LightingBake::CollectBuiltLightmapTextures(BuildData, LightmapTextures);
	TotalLightmapTextures = LightmapTextures.Num();

	for (int32 Index = 0; Index < LightmapTextures.Num(); ++Index)
	{
		UTexture2D Tex = LightmapTextures[Index];
		if (Tex == nullptr)
		{
			continue;
		}

		bool bIsVT = Tex.VirtualTextureStreaming;
		TotalLightmapVRAMBytes += LightingBake::GetTextureMemoryBytes(Tex);
		if (bIsVT)
		{
			VirtualStreamedCount += 1;
		}
		else
		{
			NonVirtualCount += 1;
		}

		if (bIsVT != bVTLighmapsCVar && MismatchedTextures.Num() < 30)
		{
			MismatchedTextures.AddString(Tex.GetName());
		}
	}
}

float TotalVRAMMB = float(TotalLightmapVRAMBytes) / (1024.0f * 1024.0f);
if (MismatchedTextures.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} lightmap textures mismatched with r.VirtualTexturedLightmaps={}.", MismatchedTextures.Num(), bVTLighmapsCVar);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} lightmap textures ({} MB VRAM, VT={}).", TotalLightmapTextures, TotalVRAMMB, bVTLighmapsCVar);
}

FJsonObject Report;
Report.SetBoolField("virtualTexturedLightmapsCVar", bVTLighmapsCVar);
Report.SetNumberField("totalLightmapTextures", TotalLightmapTextures);
Report.SetNumberField("virtualStreamedCount", VirtualStreamedCount);
Report.SetNumberField("nonVirtualCount", NonVirtualCount);
Report.SetNumberField("totalLightmapVRAMMB", TotalVRAMMB);
Report.SetArrayField("mismatchedTextures", MismatchedTextures);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
