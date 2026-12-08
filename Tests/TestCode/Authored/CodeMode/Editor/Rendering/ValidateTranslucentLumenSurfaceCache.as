/**
 * @version v1
 * @summary Audits translucent and additive meshes in the active level that still enable distance field lighting and waste Lumen Surface Cache resources.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * validate-translucent-lumen-surface-cache
 */
/**
 * @begin validate-translucent-lumen-surface-cache
 * @summary Inspects level static mesh components with bAffectDistanceFieldLighting enabled whose materials are exclusively translucent or additive.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

FJsonArray WastedLumenPrimitives;
int32 InspectedCount = 0;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	UStaticMeshComponent MeshComp = Actor.StaticMeshComponent;
	if (MeshComp == nullptr || !MeshComp.bAffectDistanceFieldLighting)
	{
		continue;
	}

	int32 NumMats = MeshComp.GetNumMaterials();
	if (NumMats <= 0)
	{
		continue;
	}

	InspectedCount += 1;
	bool bHasOpaqueSlot = false;
	int32 TranslucentSlotCount = 0;

	for (int32 SlotIdx = 0; SlotIdx < NumMats; ++SlotIdx)
	{
		UMaterialInterface MatInterface = MeshComp.GetMaterial(SlotIdx);
		if (MatInterface == nullptr)
		{
			continue;
		}
		EBlendMode BlendMode = MaterialAudit::GetEffectiveBlendMode(MatInterface);
		if (BlendMode == EBlendMode::BLEND_Translucent || BlendMode == EBlendMode::BLEND_Additive || BlendMode == EBlendMode::BLEND_Modulate)
		{
			TranslucentSlotCount += 1;
		}
		else
		{
			bHasOpaqueSlot = true;
		}
	}

	if (!bHasOpaqueSlot && TranslucentSlotCount > 0)
	{
		FJsonObject Entry;
		Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
		Entry.SetNumberField("translucentSlots", TranslucentSlotCount);
		Entry.SetNumberField("boundsRadiusCm", MeshComp.Bounds.SphereRadius);
		Entry.SetStringField("recommendation", "Disable bAffectDistanceFieldLighting on purely translucent meshes.");
		WastedLumenPrimitives.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedLumenPrimitives", InspectedCount);
Report.SetNumberField("wastedPrimitiveCount", WastedLumenPrimitives.Num());
Report.SetArrayField("wastedPrimitives", WastedLumenPrimitives);

if (WastedLumenPrimitives.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} purely translucent mesh components with bAffectDistanceFieldLighting still enabled.", WastedLumenPrimitives.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} Lumen-contributing static mesh components include opaque surface coverage.", InspectedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
