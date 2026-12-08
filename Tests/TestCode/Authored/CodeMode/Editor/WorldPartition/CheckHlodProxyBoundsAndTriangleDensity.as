/**
 * @version v1
 * @summary Audits loaded World Partition HLOD proxy actors for degenerate bounds, zero-component shells, or unexpected hidden flags.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-hlod-proxy-bounds-and-triangle-density
 */
/**
 * @begin check-hlod-proxy-bounds-and-triangle-density
 * @summary Scans loaded actors whose class name indicates WorldPartitionHLOD, validates primitive components and bounds extents, and flags broken or hidden HLOD proxies.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for HLOD proxy audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

int32 HlodActorCount = 0;
int32 EmptyProxyCount = 0;
int32 HiddenProxyCount = 0;
int32 DegenerateBoundsCount = 0;
FJsonArray Issues;

for (int32 Index = 0; Index < AllActors.Num(); ++Index)
{
	AActor Actor = AllActors[Index];
	if (Actor == nullptr || Actor.GetClass() == nullptr)
	{
		continue;
	}

	FString ClassName = FString::Format("{}", Actor.GetClass().GetName());
	if (!ClassName.Contains("WorldPartitionHLOD"))
	{
		continue;
	}

	HlodActorCount += 1;
	TArray<UPrimitiveComponent> PrimComps;
	Actor.GetComponentsByClass(PrimComps);

	bool bIsEmpty = (PrimComps.Num() == 0);
	bool bIsHidden = Actor.IsHidden();
	float64 MaxRadius = 0.0;

	for (int32 CompIdx = 0; CompIdx < PrimComps.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = PrimComps[CompIdx];
		if (Prim != nullptr)
		{
			MaxRadius = FMath::Max(MaxRadius, Prim.GetBoundsRadius());
		}
	}

	bool bDegenerateBounds = (!bIsEmpty && MaxRadius < 10.0);
	if (bIsEmpty)
	{
		EmptyProxyCount += 1;
	}
	if (bIsHidden)
	{
		HiddenProxyCount += 1;
	}
	if (bDegenerateBounds)
	{
		DegenerateBoundsCount += 1;
	}

	if (bIsEmpty || bIsHidden || bDegenerateBounds)
	{
		FJsonObject Issue;
		Issue.SetStringField("label", Actor.GetActorNameOrLabel());
		Issue.SetNumberField("primitiveCount", PrimComps.Num());
		Issue.SetNumberField("maxBoundsRadiusCm", MaxRadius);
		Issue.SetBoolField("isEmpty", bIsEmpty);
		Issue.SetBoolField("isHidden", bIsHidden);
		Issue.SetBoolField("degenerateBounds", bDegenerateBounds);
		Issues.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("hlodActorCount", HlodActorCount);
Report.SetNumberField("emptyProxyCount", EmptyProxyCount);
Report.SetNumberField("hiddenProxyCount", HiddenProxyCount);
Report.SetNumberField("degenerateBoundsCount", DegenerateBoundsCount);
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Audited {} HLOD proxy actors: {} empty, {} hidden, {} degenerate bounds.", HlodActorCount, EmptyProxyCount, HiddenProxyCount, DegenerateBoundsCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
