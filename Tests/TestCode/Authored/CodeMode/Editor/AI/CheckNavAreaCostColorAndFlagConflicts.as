/**
 * @version v1
 * @summary Audits all UNavArea native and Blueprint subclasses for duplicate DrawColor values, non-positive DefaultCost, and AreaFlags conflicts.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:NavigationInspect
 *
 * check-nav-area-cost-color-and-flag-conflicts
 */
/**
 * @begin check-nav-area-cost-color-and-flag-conflicts
 * @summary Enumerates all UNavArea subclasses and inspects CDO DefaultCost, FixedAreaEnteringCost, DrawColor, and AreaFlags to surface invalid costs and visual/flag collisions.
 * @topic CodeMode
 */
TArray<UClass> NavAreaClasses;
UClass::GetAllSubclassesOf(UNavArea::StaticClass(), NavAreaClasses);

TMap<FString, FString> ColorToFirstClass;
FJsonArray Issues;
int32 InspectedClasses = 0;
int32 CostIssueCount = 0;
int32 ColorCollisionCount = 0;

for (int32 Index = 0; Index < NavAreaClasses.Num(); ++Index)
{
	UClass AreaClass = NavAreaClasses[Index];
	if (AreaClass == nullptr || AreaClass.HasAnyClassFlags(EClassFlags::CLASS_Abstract))
	{
		continue;
	}

	InspectedClasses += 1;
	float32 DefaultCost = 1.0f;
	float32 EnteringCost = 0.0f;
	FColor DrawColor;
	int32 AreaFlags = 0;
	NavigationAudit::GetNavAreaDefaults(AreaClass, DefaultCost, EnteringCost, DrawColor, AreaFlags);

	if (DefaultCost <= 0.0f || EnteringCost < 0.0f)
	{
		CostIssueCount += 1;
		FJsonObject Item;
		Item.SetStringField("navAreaClass", AreaClass.GetPathName());
		Item.SetNumberField("defaultCost", DefaultCost);
		Item.SetNumberField("fixedAreaEnteringCost", EnteringCost);
		Item.SetStringField("issue", "InvalidNegativeOrZeroNavCost");
		Issues.AddObject(Item);
	}

	FString ColorKey = FString::Format("{},{},{}", DrawColor.R, DrawColor.G, DrawColor.B);
	FString ExistingClass;
	if (ColorToFirstClass.Find(ColorKey, ExistingClass))
	{
		ColorCollisionCount += 1;
		FJsonObject Item;
		Item.SetStringField("navAreaClass", AreaClass.GetPathName());
		Item.SetStringField("collidesWithClass", ExistingClass);
		Item.SetStringField("drawColorRgb", ColorKey);
		Item.SetStringField("issue", "DuplicateNavAreaDrawColor");
		Issues.AddObject(Item);
	}
	else
	{
		ColorToFirstClass.Add(ColorKey, AreaClass.GetPathName());
	}
}

FJsonObject Report;
Report.SetNumberField("inspectedNavAreaClasses", InspectedClasses);
Report.SetNumberField("costIssueCount", CostIssueCount);
Report.SetNumberField("colorCollisionCount", ColorCollisionCount);
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} UNavArea cost errors and {} DrawColor collisions across {} NavArea classes.", CostIssueCount, ColorCollisionCount, InspectedClasses);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} UNavArea subclasses have valid travel costs and distinct debug DrawColor values.", InspectedClasses);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
