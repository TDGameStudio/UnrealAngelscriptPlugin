/**
 * @version v1
 * @summary Audits Blueprint CDO property overrides against their AngelScript base class defaults using Reflection::DiffAgainstArchetype.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:FPropertyBridge
 *
 * check-cdo-property-overrides-against-as-base
 */
/**
 * @begin check-cdo-property-overrides-against-as-base
 * @summary Enumerates Blueprint CDOs derived from AngelScript AActor classes and diffs their serialized property values against archetype defaults.
 * @topic CodeMode
 */
TArray<UClass> ActorClasses;
UClass::GetAllSubclassesOf(AActor::StaticClass(), ActorClasses);

FJsonArray OverrideReports;
int32 AuditedCDOs = 0;
int32 TotalOverriddenProperties = 0;

for (int32 Index = 0; Index < ActorClasses.Num(); ++Index)
{
	UClass Cls = ActorClasses[Index];
	if (Cls == nullptr || !Cls.HasAnyClassFlags(CLASS_CompiledFromBlueprint))
	{
		continue;
	}

	UClass SuperCls = Cls.GetSuperClass();
	if (SuperCls == nullptr || SuperCls.GetScriptModuleName().IsEmpty())
	{
		continue;
	}

	UObject CDO = Cls.GetDefaultObject(false);
	if (CDO == nullptr)
	{
		continue;
	}

	AuditedCDOs += 1;
	TArray<FPropertyDiffEntry> Diffs;
	Reflection::DiffAgainstArchetype(CDO, Diffs);

	if (Diffs.Num() > 0)
	{
		TotalOverriddenProperties += Diffs.Num();
		FJsonArray DiffArray;
		for (int32 DIdx = 0; DIdx < Diffs.Num(); ++DIdx)
		{
			FJsonObject DiffObj;
			DiffObj.SetStringField("property", Diffs[DIdx].PropertyName);
			DiffObj.SetStringField("defaultValue", Diffs[DIdx].ArchetypeValueText);
			DiffObj.SetStringField("overrideValue", Diffs[DIdx].CurrentValueText);
			DiffArray.AddObject(DiffObj);
		}

		FJsonObject Entry;
		Entry.SetStringField("blueprintClass", Cls.GetName());
		Entry.SetStringField("asParentClass", SuperCls.GetName());
		Entry.SetNumberField("overrideCount", Diffs.Num());
		Entry.SetArrayField("overrides", DiffArray);
		OverrideReports.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("auditedASDerivedCDOs", AuditedCDOs);
Report.SetNumberField("cdosWithOverrides", OverrideReports.Num());
Report.SetNumberField("totalOverriddenProperties", TotalOverriddenProperties);
Report.SetArrayField("overrideReports", OverrideReports);

UE_LOGFMT(LogAngelscript, Log, "Audited {} AS-derived Blueprint CDOs: {} contain {} total property overrides.", AuditedCDOs, OverrideReports.Num(), TotalOverriddenProperties);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
