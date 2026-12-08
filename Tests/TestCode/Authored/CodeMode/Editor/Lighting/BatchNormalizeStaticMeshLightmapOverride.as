/**
 * @version v1
 * @summary Normalizes excessive static mesh lightmap resolution overrides into power-of-two tiers based on actor bounds.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 * @topic Cap:LightingBake
 *
 * batch-normalize-static-mesh-lightmap-override
 */
/**
 * @begin batch-normalize-static-mesh-lightmap-override
 * @summary Clamps OverriddenLightMapRes on static actors to bounded power-of-two tiers and records every modified actor.
 * @topic CodeMode
 */
TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

int32 ModifiedCount = 0;
int32 SkippedCount = 0;
FJsonArray NormalizedList;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor Actor = MeshActors[Index];
	if (Actor == nullptr || Actor.StaticMeshComponent == nullptr)
	{
		continue;
	}

	UStaticMeshComponent Comp = Actor.StaticMeshComponent;
	if (Comp.Mobility != EComponentMobility::Static)
	{
		SkippedCount += 1;
		continue;
	}

	bool bOverride = Reflection::GetEditorPropertyBool(Comp, "bOverrideLightMapRes");
	if (!bOverride)
	{
		SkippedCount += 1;
		continue;
	}

	int32 CurrentRes = Reflection::GetEditorPropertyInt(Comp, "OverriddenLightMapRes");
	FVector Extent = Comp.GetBoundsExtent();
	float MaxDimCm = FMath::Max(Extent.X, FMath::Max(Extent.Y, Extent.Z)) * 2.0f;

	int32 TargetCap = 64;
	if (MaxDimCm > 1600.0f)
	{
		TargetCap = 512;
	}
	else if (MaxDimCm > 600.0f)
	{
		TargetCap = 256;
	}
	else if (MaxDimCm > 200.0f)
	{
		TargetCap = 128;
	}

	if (CurrentRes > TargetCap)
	{
		Actor.Modify();
		Comp.Modify();
		Reflection::SetEditorPropertyInt(Comp, "OverriddenLightMapRes", TargetCap);
		ModifiedCount += 1;

		FJsonObject Change;
		Change.SetStringField("actor", Actor.GetActorNameOrLabel());
		Change.SetNumberField("previousRes", CurrentRes);
		Change.SetNumberField("newRes", TargetCap);
		Change.SetNumberField("maxDimCm", MaxDimCm);
		NormalizedList.AddObject(Change);
	}
}

UE_LOGFMT(LogAngelscript, Log, "Normalized lightmap overrides on {} static mesh actors ({} skipped).", ModifiedCount, SkippedCount);

FJsonObject Report;
Report.SetNumberField("modifiedCount", ModifiedCount);
Report.SetNumberField("skippedCount", SkippedCount);
Report.SetArrayField("normalizedActors", NormalizedList);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
