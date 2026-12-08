/**
 * @version v1
 * @summary Audits UNiagaraMeshRendererProperties for high-triangle static meshes, excessive material slots, or unnecessary shadow casting.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:AnimAudioNiagara
 *
 * check-niagara-mesh-renderer-nanite-mat-slots
 */
/**
 * @begin check-niagara-mesh-renderer-nanite-mat-slots
 * @summary Inspects Niagara mesh particle renderers and flags meshes exceeding 2500 triangles or using more than 2 material slots.
 * @topic CodeMode
 */
int32 MaxParticleMeshTriangles = 2500;
int32 MaxParticleMaterialSlots = 2;

TArray<FAssetData> NiagaraAssets;
IAssetRegistry::GetAssetsByPath(FName("/Game/VFX"), NiagaraAssets, true);

FJsonArray HeavyMeshRenderers;
int32 AuditedMeshRenderers = 0;

for (int32 Index = 0; Index < NiagaraAssets.Num(); ++Index)
{
	UNiagaraSystem System = Cast<UNiagaraSystem>(NiagaraAssets[Index].GetAsset());
	if (System == nullptr)
	{
		continue;
	}

	TArray<FNiagaraEmitterHandle> Handles = System.GetEmitterHandles();
	for (int32 EmitterIdx = 0; EmitterIdx < Handles.Num(); ++EmitterIdx)
	{
		if (!Handles[EmitterIdx].GetIsEnabled())
		{
			continue;
		}

		TArray<UNiagaraRendererProperties> Renderers = NiagaraAudit::GetEmitterRenderers(Handles[EmitterIdx]);
		for (int32 RenIdx = 0; RenIdx < Renderers.Num(); ++RenIdx)
		{
			UNiagaraMeshRendererProperties MeshRen = Cast<UNiagaraMeshRendererProperties>(Renderers[RenIdx]);
			if (MeshRen == nullptr || !MeshRen.GetIsEnabled())
			{
				continue;
			}

			AuditedMeshRenderers += 1;
			TArray<UStaticMesh> BoundMeshes = NiagaraAudit::GetMeshRendererMeshes(MeshRen);
			for (int32 MeshIdx = 0; MeshIdx < BoundMeshes.Num(); ++MeshIdx)
			{
				UStaticMesh Mesh = BoundMeshes[MeshIdx];
				if (Mesh == nullptr)
				{
					continue;
				}

				int32 NumTris = Mesh.GetNumTriangles(0);
				int32 NumMats = Mesh.GetStaticMaterials().Num();
				if (NumTris > MaxParticleMeshTriangles || NumMats > MaxParticleMaterialSlots)
				{
					FJsonObject Entry;
					Entry.SetStringField("systemPath", System.GetPathName());
					Entry.SetStringField("emitterName", Handles[EmitterIdx].GetName().ToString());
					Entry.SetStringField("meshPath", Mesh.GetPathName());
					Entry.SetNumberField("lod0Triangles", NumTris);
					Entry.SetNumberField("materialSlots", NumMats);
					Entry.SetBoolField("castsShadows", MeshRen.bCastShadows);
					HeavyMeshRenderers.AddObject(Entry);
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedMeshRenderers", AuditedMeshRenderers);
Report.SetNumberField("heavyMeshRendererCount", HeavyMeshRenderers.Num());
Report.SetArrayField("heavyMeshRenderers", HeavyMeshRenderers);

UE_LOGFMT(LogAngelscript, Log, "Audited {} Niagara mesh renderers; {} reference heavy meshes or excessive material slots.", AuditedMeshRenderers, HeavyMeshRenderers.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
