/**
 * @version v1
 * @summary Audits primitive components using Runtime Virtual Texture output materials that have an empty RuntimeVirtualTextures array.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * check-rvt-writer-components-missing-vt-slot
 */
/**
 * @begin check-rvt-writer-components-missing-vt-slot
 * @summary Scans level primitive components for materials containing RVT output nodes where the component RuntimeVirtualTextures list is empty.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

FJsonArray MissingRvtTargets;
int32 RvtMaterialWriterCount = 0;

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
		if (Prim == nullptr)
		{
			continue;
		}

		bool bHasRvtOutputMaterial = false;
		FString WriterMaterialPath = "None";
		int32 NumMats = Prim.GetNumMaterials();
		for (int32 SlotIdx = 0; SlotIdx < NumMats; ++SlotIdx)
		{
			UMaterialInterface MatInterface = Prim.GetMaterial(SlotIdx);
			if (MatInterface != nullptr && MaterialAudit::HasRuntimeVirtualTextureOutput(MatInterface))
			{
				bHasRvtOutputMaterial = true;
				WriterMaterialPath = MatInterface.GetPathName();
				break;
			}
		}

		if (!bHasRvtOutputMaterial)
		{
			continue;
		}

		RvtMaterialWriterCount += 1;
		FString RvtArrayText = CodeMode::Reflection::GetPropertyText(Prim, "RuntimeVirtualTextures");
		if (RvtArrayText.IsEmpty() || RvtArrayText == "()")
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetStringField("componentName", Prim.GetName());
			Entry.SetStringField("writerMaterial", WriterMaterialPath);
			Entry.SetStringField("issue", "Material writes to Runtime Virtual Texture but component RuntimeVirtualTextures slot array is empty.");
			MissingRvtTargets.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("rvtWriterComponentsFound", RvtMaterialWriterCount);
Report.SetNumberField("missingRvtTargetCount", MissingRvtTargets.Num());
Report.SetArrayField("missingRvtTargets", MissingRvtTargets);

if (MissingRvtTargets.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} RVT writer components with no RuntimeVirtualTextures target assigned.", MissingRvtTargets.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} RVT writer components have valid RuntimeVirtualTextures targets.", RvtMaterialWriterCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
