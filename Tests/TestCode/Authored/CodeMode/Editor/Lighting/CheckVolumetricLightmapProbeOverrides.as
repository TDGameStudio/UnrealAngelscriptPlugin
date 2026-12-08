/**
 * @version v1
 * @summary Audits ForceVolumetric and ForceSurface LightmapType overrides across static mesh actors for misapplied lighting modes.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:LightingBake
 *
 * check-volumetric-lightmap-probe-overrides
 */
/**
 * @begin check-volumetric-lightmap-probe-overrides
 * @summary Checks UPrimitiveComponent LightmapType overrides to catch large architectural meshes forced to volumetric probes or movable props forced to surface lightmaps.
 * @topic CodeMode
 */
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

int32 ForceVolumetricOnLargeCount = 0;
int32 ForceSurfaceOnMovableCount = 0;
int32 DefaultTypeCount = 0;
FJsonArray MisappliedOverrides;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.StaticMeshComponent == nullptr)
	{
		continue;
	}

	UStaticMeshComponent Comp = Actor.StaticMeshComponent;
	FString LightmapTypeStr = CodeMode::Reflection::GetPropertyText(Comp, "LightmapType");
	FVector Extent = Comp.GetBoundsExtent();
	float MaxDimCm = FMath::Max(Extent.X, FMath::Max(Extent.Y, Extent.Z)) * 2.0f;

	if (LightmapTypeStr == "ForceVolumetric" && Comp.Mobility == EComponentMobility::Static && MaxDimCm > 400.0f)
	{
		ForceVolumetricOnLargeCount += 1;
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("lightmapType", LightmapTypeStr);
		Item.SetNumberField("maxDimCm", MaxDimCm);
		Item.SetStringField("reason", "LargeStaticMeshForcedVolumetric");
		MisappliedOverrides.AddObject(Item);
	}
	else if (LightmapTypeStr == "ForceSurface" && Comp.Mobility == EComponentMobility::Movable)
	{
		ForceSurfaceOnMovableCount += 1;
		FJsonObject Item;
		Item.SetStringField("actor", Actor.GetActorNameOrLabel());
		Item.SetStringField("lightmapType", LightmapTypeStr);
		Item.SetNumberField("maxDimCm", MaxDimCm);
		Item.SetStringField("reason", "MovableMeshForcedSurface");
		MisappliedOverrides.AddObject(Item);
	}
	else
	{
		DefaultTypeCount += 1;
	}
}

UE_LOGFMT(LogAngelscript, Log, "LightmapType override audit: {} large ForceVolumetric, {} movable ForceSurface.", ForceVolumetricOnLargeCount, ForceSurfaceOnMovableCount);

FJsonObject Report;
Report.SetNumberField("scannedActors", MeshActors.Num());
Report.SetNumberField("forceVolumetricOnLargeCount", ForceVolumetricOnLargeCount);
Report.SetNumberField("forceSurfaceOnMovableCount", ForceSurfaceOnMovableCount);
Report.SetNumberField("defaultOrValidCount", DefaultTypeCount);
Report.SetArrayField("misappliedOverrides", MisappliedOverrides);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
