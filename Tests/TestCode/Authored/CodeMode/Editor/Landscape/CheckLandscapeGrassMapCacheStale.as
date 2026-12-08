/**
 * @version v1
 * @summary Audits landscape components for stale or missing procedural grass map caches before cooking or HLOD generation.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * check-landscape-grass-map-cache-stale
 */
/**
 * @begin check-landscape-grass-map-cache-stale
 * @summary Checks each ULandscapeComponent grass data validity and outdated hash state to flag tiles needing grass map rebuilds.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape grass map staleness audit.");
}

TArray<ALandscapeProxy> Proxies;
GetAllActorsOfClass(Proxies);

int32 TotalComponents = 0;
int32 StaleCount = 0;
int32 MissingDataCount = 0;
FJsonArray StaleComponents;

for (int32 ProxyIdx = 0; ProxyIdx < Proxies.Num(); ++ProxyIdx)
{
	ALandscapeProxy Proxy = Proxies[ProxyIdx];
	if (Proxy == nullptr)
	{
		continue;
	}

	TArray<ULandscapeComponent> Components;
	Proxy.GetComponentsByClass(Components);

	for (int32 CompIdx = 0; CompIdx < Components.Num(); ++CompIdx)
	{
		ULandscapeComponent Comp = Components[CompIdx];
		if (Comp == nullptr)
		{
			continue;
		}

		TotalComponents += 1;
		bool bIsOutdated = Comp.IsGrassMapOutdated();
		bool bHasGrassData = Comp.HasGrassData();

		if (bIsOutdated)
		{
			StaleCount += 1;
		}
		if (!bHasGrassData)
		{
			MissingDataCount += 1;
		}

		if (bIsOutdated || !bHasGrassData)
		{
			FJsonObject Entry;
			Entry.SetStringField("proxyLabel", Proxy.GetActorNameOrLabel());
			Entry.SetStringField("componentName", Comp.GetName());
			Entry.SetBoolField("isGrassMapOutdated", bIsOutdated);
			Entry.SetBoolField("hasGrassData", bHasGrassData);
			Entry.SetNumberField("sectionBaseX", Comp.SectionBaseX);
			Entry.SetNumberField("sectionBaseY", Comp.SectionBaseY);
			StaleComponents.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalComponents", TotalComponents);
Report.SetNumberField("staleGrassMapCount", StaleCount);
Report.SetNumberField("missingGrassDataCount", MissingDataCount);
Report.SetArrayField("staleComponents", StaleComponents);

if (StaleCount > 0 || MissingDataCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} stale and {} missing landscape grass map caches across {} components.", StaleCount, MissingDataCount, TotalComponents);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} landscape components have up-to-date grass map caches.", TotalComponents);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
