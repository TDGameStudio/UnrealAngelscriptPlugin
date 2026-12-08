/**
 * @version v1
 * @summary Audits translucent and additive primitives visible in the Ray Tracing scene that trigger expensive ray-traced translucency bounces.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:MeshDescription
 *
 * check-translucent-materials-in-rt-scene
 */
/**
 * @begin check-translucent-materials-in-rt-scene
 * @summary Scans level primitive components with bVisibleInRayTracing enabled and reports slots using BLEND_Translucent or BLEND_Additive materials.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray TranslucentRtEntries;
int32 InspectedRtComponents = 0;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UPrimitiveComponent> PrimComps;
	Actor.GetComponentsByClass(PrimComps);

	for (int32 CompIdx = 0; CompIdx < PrimComps.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = PrimComps[CompIdx];
		if (Prim == nullptr || !Prim.IsVisible() || !Prim.bVisibleInRayTracing)
		{
			continue;
		}

		InspectedRtComponents += 1;
		int32 NumMats = Prim.GetNumMaterials();
		for (int32 SlotIdx = 0; SlotIdx < NumMats; ++SlotIdx)
		{
			UMaterialInterface MatInterface = Prim.GetMaterial(SlotIdx);
			if (MatInterface == nullptr)
			{
				continue;
			}

			EBlendMode BlendMode = MaterialAudit::GetEffectiveBlendMode(MatInterface);
			if (BlendMode == EBlendMode::BLEND_Translucent || BlendMode == EBlendMode::BLEND_Additive)
			{
				FJsonObject Entry;
				Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
				Entry.SetStringField("componentName", Prim.GetName());
				Entry.SetStringField("materialPath", MatInterface.GetPathName());
				Entry.SetStringField("blendMode", FString::Format("{}", BlendMode));
				Entry.SetNumberField("slotIndex", SlotIdx);
				TranslucentRtEntries.AddObject(Entry);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedRtComponents", InspectedRtComponents);
Report.SetNumberField("translucentRtSlotCount", TranslucentRtEntries.Num());
Report.SetArrayField("translucentRtEntries", TranslucentRtEntries);

if (TranslucentRtEntries.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} translucent or additive material slots visible in the Ray Tracing scene.", TranslucentRtEntries.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "No translucent or additive material slots found in Ray Tracing across {} components.", InspectedRtComponents);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
