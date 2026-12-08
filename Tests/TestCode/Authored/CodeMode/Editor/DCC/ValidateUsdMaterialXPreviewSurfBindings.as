/**
 * @version v1
 * @summary Audits USD stage mesh prims for unbound material slots, missing UsdPreviewSurface textures, and MaterialX fallback assignments.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * validate-usd-material-x-preview-surf-bindings
 */
/**
 * @begin validate-usd-material-x-preview-surf-bindings
 * @summary Inspects UsdShade material bindings on all AUsdStageActor mesh prims to detect unbound slots, unresolved texture URIs, and default grey fallbacks.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for USD material binding audit.");
}

TArray<AActor> StageActors;
GetAllActorsOfClass(AUsdStageActor::StaticClass(), StageActors);

int32 MeshPrimsChecked = 0;
int32 UnboundSlotCount = 0;
int32 BrokenTextureCount = 0;
int32 FallbackMaterialCount = 0;
FJsonArray MaterialFindings;

for (int32 StageIdx = 0; StageIdx < StageActors.Num(); ++StageIdx)
{
	AUsdStageActor StageActor = Cast<AUsdStageActor>(StageActors[StageIdx]);
	if (StageActor == nullptr)
	{
		continue;
	}

	TArray<FString> MeshPrims;
	UsdStageAudit::GetMeshPrimPaths(StageActor, MeshPrims);

	for (int32 MeshIdx = 0; MeshIdx < MeshPrims.Num(); ++MeshIdx)
	{
		FString PrimPath = MeshPrims[MeshIdx];
		MeshPrimsChecked += 1;

		FString BoundMaterialPath = UsdStageAudit::GetBoundMaterialPrimPath(StageActor, PrimPath);
		FString ShaderSchema = UsdStageAudit::GetMaterialShaderSchema(StageActor, BoundMaterialPath);
		bool bUsesFallback = UsdStageAudit::IsUsingDefaultFallbackMaterial(StageActor, PrimPath);

		TArray<FString> MissingTextures;
		UsdStageAudit::GetUnresolvedMaterialTexturePaths(StageActor, BoundMaterialPath, MissingTextures);

		if (BoundMaterialPath.IsEmpty())
		{
			UnboundSlotCount += 1;
		}
		if (bUsesFallback)
		{
			FallbackMaterialCount += 1;
		}
		BrokenTextureCount += MissingTextures.Num();

		if (BoundMaterialPath.IsEmpty() || bUsesFallback || MissingTextures.Num() > 0)
		{
			FJsonArray MissingTexJson;
			for (int32 TexIdx = 0; TexIdx < MissingTextures.Num(); ++TexIdx)
			{
				MissingTexJson.AddString(MissingTextures[TexIdx]);
			}

			FJsonObject Issue;
			Issue.SetStringField("stage", StageActor.GetActorNameOrLabel());
			Issue.SetStringField("meshPrim", PrimPath);
			Issue.SetStringField("boundMaterial", BoundMaterialPath);
			Issue.SetStringField("shaderSchema", ShaderSchema);
			Issue.SetBoolField("usingFallbackMaterial", bUsesFallback);
			Issue.SetArrayField("missingTextures", MissingTexJson);
			MaterialFindings.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("meshPrimsChecked", MeshPrimsChecked);
Report.SetNumberField("unboundSlotCount", UnboundSlotCount);
Report.SetNumberField("fallbackMaterialCount", FallbackMaterialCount);
Report.SetNumberField("brokenTextureCount", BrokenTextureCount);
Report.SetArrayField("findings", MaterialFindings);

if (MaterialFindings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "USD material audit found {} unbound prims, {} MaterialX/PreviewSurface fallbacks, and {} missing textures.", UnboundSlotCount, FallbackMaterialCount, BrokenTextureCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "USD material audit passed across {} mesh prims.", MeshPrimsChecked);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
