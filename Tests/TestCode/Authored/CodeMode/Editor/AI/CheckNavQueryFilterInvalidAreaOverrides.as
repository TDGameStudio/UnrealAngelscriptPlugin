/**
 * @version v1
 * @summary Audits UNavigationQueryFilter Blueprints and subclasses for null AreaClass entries, duplicate area overrides, and negative cost overrides.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:NavigationInspect
 *
 * check-nav-query-filter-invalid-area-overrides
 */
/**
 * @begin check-nav-query-filter-invalid-area-overrides
 * @summary Inspects FNavigationFilterArea overrides on all UNavigationQueryFilter subclasses to flag null or deprecated UNavArea references, negative costs, and duplicate area entries.
 * @topic CodeMode
 */
TArray<UClass> FilterClasses;
UClass::GetAllSubclassesOf(UNavigationQueryFilter::StaticClass(), FilterClasses);

FJsonArray Issues;
int32 InspectedFilters = 0;
int32 NullAreaCount = 0;
int32 DuplicateAreaCount = 0;
int32 NegativeCostCount = 0;

for (int32 Index = 0; Index < FilterClasses.Num(); ++Index)
{
	UClass FilterClass = FilterClasses[Index];
	if (FilterClass == nullptr || FilterClass.HasAnyClassFlags(EClassFlags::CLASS_Abstract))
	{
		continue;
	}

	InspectedFilters += 1;
	TArray<FString> AreaClassPaths;
	TArray<float32> TravelCosts;
	TArray<float32> EnteringCosts;
	TArray<bool> OverrideTravelFlags;
	TArray<bool> OverrideEnteringFlags;
	NavigationAudit::InspectQueryFilterAreas(FilterClass, AreaClassPaths, TravelCosts, EnteringCosts, OverrideTravelFlags, OverrideEnteringFlags);

	TMap<FString, int32> SeenAreaCounts;
	for (int32 AIdx = 0; AIdx < AreaClassPaths.Num(); ++AIdx)
	{
		FString AreaPath = AreaClassPaths[AIdx];
		if (AreaPath.IsEmpty() || AreaPath == "None")
		{
			NullAreaCount += 1;
			FJsonObject Item;
			Item.SetStringField("filterClass", FilterClass.GetPathName());
			Item.SetNumberField("areaIndex", AIdx);
			Item.SetStringField("issue", "NullNavAreaClassInFilter");
			Issues.AddObject(Item);
			continue;
		}

		int32 Seen = 0;
		SeenAreaCounts.Find(AreaPath, Seen);
		if (Seen >= 1)
		{
			DuplicateAreaCount += 1;
			FJsonObject Item;
			Item.SetStringField("filterClass", FilterClass.GetPathName());
			Item.SetStringField("areaClass", AreaPath);
			Item.SetStringField("issue", "DuplicateNavAreaOverride");
			Issues.AddObject(Item);
		}
		SeenAreaCounts.Add(AreaPath, Seen + 1);

		bool bBadTravel = OverrideTravelFlags[AIdx] && (TravelCosts[AIdx] <= 0.0f);
		bool bBadEnter = OverrideEnteringFlags[AIdx] && (EnteringCosts[AIdx] < 0.0f);
		if (bBadTravel || bBadEnter)
		{
			NegativeCostCount += 1;
			FJsonObject Item;
			Item.SetStringField("filterClass", FilterClass.GetPathName());
			Item.SetStringField("areaClass", AreaPath);
			Item.SetNumberField("travelCostOverride", TravelCosts[AIdx]);
			Item.SetNumberField("enteringCostOverride", EnteringCosts[AIdx]);
			Item.SetStringField("issue", "InvalidNegativeOrZeroOverrideCost");
			Issues.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedFilterClasses", InspectedFilters);
Report.SetNumberField("nullAreaCount", NullAreaCount);
Report.SetNumberField("duplicateAreaCount", DuplicateAreaCount);
Report.SetNumberField("negativeCostCount", NegativeCostCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} UNavigationQueryFilter issues ({} null areas, {} duplicates, {} invalid costs).", Issues.Num(), NullAreaCount, DuplicateAreaCount, NegativeCostCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UNavigationQueryFilter subclasses have valid, unique UNavArea overrides.", InspectedFilters);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
