/**
 * @version v1
 * @summary Inspects level primitive components using translucent or additive materials to flag large screen-coverage overdraw risks and sort-priority collisions.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ActorScene
 *
 * check-mobile-translucent-overdraw-sorting-lay
 */
/**
 * @begin check-mobile-translucent-overdraw-sorting-lay
 * @summary Evaluates UPrimitiveComponent bounds and material BlendModes in the active level to detect oversized mobile translucent surfaces and unconfigured TranslucencySortPriority.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world available for mobile translucent overdraw audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

const float64 LargeTranslucentRadiusCm = 1200.0;
int32 PrimitivesScanned = 0;
int32 TranslucentPrimitivesCount = 0;
int32 OversizedOverdrawCount = 0;
TMap<int32, int32> SortPriorityHistogram;
FJsonArray OverdrawRisks;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.IsHidden())
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Actor.GetComponentsByClass(UPrimitiveComponent::StaticClass(), Prims);

	for (int32 PrimIdx = 0; PrimIdx < Prims.Num(); ++PrimIdx)
	{
		UPrimitiveComponent Prim = Prims[PrimIdx];
		PrimitivesScanned += 1;

		int32 NumMats = Prim.GetNumMaterials();
		bool bUsesTranslucent = false;
		FString BlendModeName;
		for (int32 MatIdx = 0; MatIdx < NumMats; ++MatIdx)
		{
			UMaterialInterface Mat = Prim.GetMaterial(MatIdx);
			if (Mat == nullptr)
			{
				continue;
			}
			FString ModeStr = MaterialAudit::GetEffectiveBlendModeName(Mat);
			if (ModeStr == "BLEND_Translucent" || ModeStr == "BLEND_Additive" || ModeStr == "BLEND_Modulate")
			{
				bUsesTranslucent = true;
				BlendModeName = ModeStr;
				break;
			}
		}

		if (!bUsesTranslucent)
		{
			continue;
		}

		TranslucentPrimitivesCount += 1;
		int32 SortPrio = Prim.TranslucencySortPriority;
		int32 PrevPrioCount = 0;
		if (SortPriorityHistogram.Find(SortPrio, PrevPrioCount))
		{
			SortPriorityHistogram[SortPrio] = PrevPrioCount + 1;
		}
		else
		{
			SortPriorityHistogram.Add(SortPrio, 1);
		}

		float64 BoundsRadius = Prim.GetBoundsRadius();
		if (BoundsRadius > LargeTranslucentRadiusCm)
		{
			OversizedOverdrawCount += 1;
			FJsonObject Hit;
			Hit.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Hit.SetStringField("component", Prim.GetName());
			Hit.SetStringField("blendMode", BlendModeName);
			Hit.SetNumberField("boundsRadiusCm", BoundsRadius);
			Hit.SetNumberField("translucencySortPriority", SortPrio);
			OverdrawRisks.AddObject(Hit);
		}
	}
}

FJsonObject SortPrioJson;
for (auto& __Pair : SortPriorityHistogram)
{
	auto PrioKey = __Pair.Key;
	auto PrioCount = __Pair.Value;
	SortPrioJson.SetNumberField(FString::Format("{}", PrioKey), PrioCount);
}

FJsonObject Report;
Report.SetNumberField("primitivesScanned", PrimitivesScanned);
Report.SetNumberField("translucentPrimitivesCount", TranslucentPrimitivesCount);
Report.SetNumberField("oversizedOverdrawCount", OversizedOverdrawCount);
Report.SetObjectField("sortPriorityHistogram", SortPrioJson);
Report.SetArrayField("overdrawRisks", OverdrawRisks);

if (OversizedOverdrawCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Mobile translucent audit found {} oversized translucent primitives (radius > {} cm) risking tile-GPU overdraw.", OversizedOverdrawCount, LargeTranslucentRadiusCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Mobile translucent audit passed across {} translucent primitives.", TranslucentPrimitivesCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
