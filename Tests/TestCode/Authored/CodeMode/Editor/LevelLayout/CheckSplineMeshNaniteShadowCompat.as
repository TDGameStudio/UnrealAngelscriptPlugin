/**
 * @version v1
 * @summary Audits USplineMeshComponent source StaticMesh Nanite enablement and Virtual Shadow Map cache invalidation compatibility.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-spline-mesh-nanite-shadow-compat
 */
/**
 * @begin check-spline-mesh-nanite-shadow-compat
 * @summary Inspects FMeshNaniteSettings and shadow cache invalidation behavior on USplineMeshComponent assets to flag costly VSM invalidation risks.
 * @topic CodeMode
 */
TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 AuditedComponents = 0;
int32 NonNaniteHighPolyCount = 0;
int32 AlwaysInvalidateVsmCount = 0;
FJsonArray CompatibilityWarnings;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USplineMeshComponent> SplineMeshes;
	Actor.GetComponentsByClass(SplineMeshes);

	for (int32 CompIdx = 0; CompIdx < SplineMeshes.Num(); ++CompIdx)
	{
		USplineMeshComponent Comp = SplineMeshes[CompIdx];
		if (Comp == nullptr || Comp.StaticMesh == nullptr)
		{
			continue;
		}

		AuditedComponents += 1;
		FMeshNaniteSettings NaniteCfg = MeshAudit::GetNaniteSettings(Comp.StaticMesh);
		int32 Lod0Tris = MeshAudit::GetLodTriangleCount(Comp.StaticMesh, 0);
		bool bAlwaysInvalidatesVsm = Comp.ShadowCacheInvalidationBehavior == EShadowCacheInvalidationBehavior::Always;
		bool bHighPolyNonNanite = !NaniteCfg.bEnabled && Lod0Tris > 15000;

		if (bAlwaysInvalidatesVsm)
		{
			AlwaysInvalidateVsmCount += 1;
		}
		if (bHighPolyNonNanite)
		{
			NonNaniteHighPolyCount += 1;
		}

		if (bAlwaysInvalidatesVsm || bHighPolyNonNanite)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Actor.GetActorNameOrLabel());
			Entry.SetStringField("component", FString::Format("{}", Comp.GetName()));
			Entry.SetStringField("staticMesh", Comp.StaticMesh.GetPathName());
			Entry.SetBoolField("naniteEnabled", NaniteCfg.bEnabled);
			Entry.SetNumberField("lod0Triangles", Lod0Tris);
			Entry.SetBoolField("alwaysInvalidatesVsm", bAlwaysInvalidatesVsm);
			CompatibilityWarnings.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSplineMeshes", AuditedComponents);
Report.SetNumberField("nonNaniteHighPolyCount", NonNaniteHighPolyCount);
Report.SetNumberField("alwaysInvalidateVsmCount", AlwaysInvalidateVsmCount);
Report.SetArrayField("compatibilityWarnings", CompatibilityWarnings);

if (CompatibilityWarnings.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} high-poly non-Nanite spline meshes and {} always-invalidating VSM spline segments.", NonNaniteHighPolyCount, AlwaysInvalidateVsmCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified Nanite and VSM shadow compatibility across {} spline mesh components.", AuditedComponents);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
