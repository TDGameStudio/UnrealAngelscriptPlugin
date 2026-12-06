/**
 * @version v1
 * @summary Audits ShadowCacheInvalidationBehavior overrides across level primitive components to catch Always invalidations on static geometry.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * audit-shadow-cache-invalidation-behavior-overrides
 */
/**
 * @begin audit-shadow-cache-invalidation-behavior-overrides
 * @summary Inspects ShadowCacheInvalidationBehavior via Reflection::GetEditorPropertyText and flags Always overrides on non-animated primitives.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active editor world is available.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AllActors);

TMap<FString, int32> ModeHistogram;
FJsonArray SuspiciousOverrides;
int32 InspectedComponents = 0;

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
		if (Prim == nullptr || !Prim.CastShadow)
		{
			continue;
		}

		InspectedComponents += 1;
		FString InvalidationMode = Reflection::GetEditorPropertyText(Prim, "ShadowCacheInvalidationBehavior");
		if (InvalidationMode.IsEmpty())
		{
			InvalidationMode = "Auto";
		}

		if (ModeHistogram.Contains(InvalidationMode))
		{
			ModeHistogram[InvalidationMode] = ModeHistogram[InvalidationMode] + 1;
		}
		else
		{
			ModeHistogram.Add(InvalidationMode, 1);
		}

		if (InvalidationMode == "Always" && Prim.Mobility == EComponentMobility::Static)
		{
			FJsonObject Entry;
			Entry.SetStringField("actorLabel", Actor.GetActorNameOrLabel());
			Entry.SetStringField("componentName", Prim.GetName());
			Entry.SetStringField("invalidationMode", InvalidationMode);
			Entry.SetStringField("issue", "Static primitive forces Always VSM cache invalidation every frame.");
			SuspiciousOverrides.AddObject(Entry);
		}
	}
}

FJsonObject HistogramJson;
for (auto Key, auto Value : ModeHistogram)
{
	HistogramJson.SetNumberField(Key, Value);
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("inspectedShadowComponents", InspectedComponents);
Report.SetObjectField("modeHistogram", HistogramJson);
Report.SetNumberField("suspiciousOverrideCount", SuspiciousOverrides.Num());
Report.SetArrayField("suspiciousOverrides", SuspiciousOverrides);

if (SuspiciousOverrides.Num() > 0)
{
	Warning(f"Found {SuspiciousOverrides.Num()} static primitives forcing Always VSM shadow cache invalidation.");
}
else
{
	Log(f"Inspected {InspectedComponents} shadow-casting primitives with no invalid Static+Always VSM overrides.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
