/**
 * @version v1
 * @summary Audits UWorldConditionSchema subclasses for duplicate context data names, null struct/class types, and empty context descriptors.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldConditionsInspect
 *
 * check-world-condition-schema-context-data
 */
/**
 * @begin check-world-condition-schema-context-data
 * @summary Inspects ContextDataDescs on every UWorldConditionSchema CDO to catch malformed or colliding FWorldConditionContextDataDesc entries.
 * @topic CodeMode
 */
TArray<UClass> SchemaClasses;
UClass::GetAllSubclassesOf(UWorldConditionSchema::StaticClass(), SchemaClasses);

FJsonArray SchemaIssues;
int32 AuditedSchemas = 0;
int32 TotalContextDescs = 0;

for (int32 CIdx = 0; CIdx < SchemaClasses.Num(); ++CIdx)
{
	UClass SchemaClass = SchemaClasses[CIdx];
	if (SchemaClass == nullptr || SchemaClass.HasAnyClassFlags(EClassFlags::CLASS_Abstract))
	{
		continue;
	}

	UWorldConditionSchema SchemaCDO = Cast<UWorldConditionSchema>(SchemaClass.GetDefaultObject());
	if (SchemaCDO == nullptr)
	{
		continue;
	}

	AuditedSchemas += 1;
	TArray<FWorldConditionContextDataDesc> Descs = SchemaCDO.GetContextDataDescs();
	TotalContextDescs += Descs.Num();

	TSet<FName> SeenNames;
	for (int32 DIdx = 0; DIdx < Descs.Num(); ++DIdx)
	{
		FWorldConditionContextDataDesc Desc = Descs[DIdx];
		bool bEmptyName = Desc.Name.IsNone();
		bool bNullStruct = Desc.Struct == nullptr;
		bool bDuplicateName = !bEmptyName && SeenNames.Contains(Desc.Name);
		SeenNames.Add(Desc.Name);

		if (bEmptyName || bNullStruct || bDuplicateName)
		{
			FJsonObject Issue;
			Issue.SetStringField("schemaClass", SchemaClass.GetName());
			Issue.SetStringField("contextName", Desc.Name.ToString());
			Issue.SetNumberField("descIndex", DIdx);
			Issue.SetBoolField("emptyName", bEmptyName);
			Issue.SetBoolField("nullStructOrClass", bNullStruct);
			Issue.SetBoolField("duplicateContextName", bDuplicateName);
			SchemaIssues.AddObject(Issue);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedSchemas", AuditedSchemas);
Report.SetNumberField("totalContextDescs", TotalContextDescs);
Report.SetNumberField("issueCount", SchemaIssues.Num());
Report.SetArrayField("schemaIssues", SchemaIssues);

if (SchemaIssues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} WorldConditionSchema context descriptor errors across {} schemas.", SchemaIssues.Num(), AuditedSchemas);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} context descriptors across {} UWorldConditionSchema classes are valid and unique.", TotalContextDescs, AuditedSchemas);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
