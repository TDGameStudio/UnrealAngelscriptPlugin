/**
 * @version v1
 * @summary Diffs a UDataTable row UScriptStruct against a target migrated struct to identify added, removed, and retyped schema fields.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:FPropertyBridge
 *
 * diff-data-table-row-struct-schema-migration
 */
/**
 * @begin diff-data-table-row-struct-schema-migration
 * @summary Compares FProperty schemas of a source DataTable row struct and a replacement UScriptStruct before executing a table migration.
 * @topic CodeMode
 */
const FString SourceTablePath = "/Game/Data/Items/DT_ArmorLegacy.DT_ArmorLegacy";
const FString TargetStructPath = "/Game/Data/Structs/F_ArmorItemV2.F_ArmorItemV2";

UDataTable SourceTable = Cast<UDataTable>(UEditorAssetSubsystem::Get().LoadAsset(SourceTablePath));
UScriptStruct TargetStruct = Cast<UScriptStruct>(UEditorAssetSubsystem::Get().LoadAsset(TargetStructPath));
if (SourceTable == nullptr || TargetStruct == nullptr)
{
	Throw("Failed to load source DataTable or target UScriptStruct.");
}

UScriptStruct SourceStruct = SourceTable.GetRowStruct();
if (SourceStruct == nullptr)
{
	Throw(FString::Format("DataTable {} has a null RowStruct.", SourceTablePath));
}

TMap<FString, FString> SourceFieldTypes;
TArray<FPropertyDescriptor> SourceProps;
Reflection::GetStructProperties(SourceStruct, SourceProps);
for (int32 SIdx = 0; SIdx < SourceProps.Num(); ++SIdx)
{
	SourceFieldTypes.Add(SourceProps[SIdx].PropertyName, SourceProps[SIdx].CppType);
}

TMap<FString, FString> TargetFieldTypes;
TArray<FPropertyDescriptor> TargetProps;
Reflection::GetStructProperties(TargetStruct, TargetProps);
for (int32 TIdx = 0; TIdx < TargetProps.Num(); ++TIdx)
{
	TargetFieldTypes.Add(TargetProps[TIdx].PropertyName, TargetProps[TIdx].CppType);
}

FJsonArray AddedFields;
FJsonArray RemovedFields;
FJsonArray RetypedFields;
int32 PreservedFieldCount = 0;

for (auto& __Pair : TargetFieldTypes)
{
	auto FieldName = __Pair.Key;
	auto TargetType = __Pair.Value;
	FString SourceType;
	if (!SourceFieldTypes.Find(FieldName, SourceType))
	{
		FJsonObject Entry;
		Entry.SetStringField("field", FieldName);
		Entry.SetStringField("newType", TargetType);
		AddedFields.AddObject(Entry);
	}
	else if (SourceType != TargetType)
	{
		FJsonObject Entry;
		Entry.SetStringField("field", FieldName);
		Entry.SetStringField("oldType", SourceType);
		Entry.SetStringField("newType", TargetType);
		RetypedFields.AddObject(Entry);
	}
	else
	{
		PreservedFieldCount += 1;
	}
}

for (auto& __Pair : SourceFieldTypes)
{
	auto FieldName = __Pair.Key;
	auto SourceType = __Pair.Value;
	if (!TargetFieldTypes.Contains(FieldName))
	{
		FJsonObject Entry;
		Entry.SetStringField("field", FieldName);
		Entry.SetStringField("oldType", SourceType);
		RemovedFields.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("sourceTable", SourceTablePath);
Report.SetStringField("sourceStruct", SourceStruct.GetName());
Report.SetStringField("targetStruct", TargetStruct.GetName());
Report.SetNumberField("affectedRowCount", SourceTable.GetRowNames().Num());
Report.SetNumberField("preservedFieldCount", PreservedFieldCount);
Report.SetArrayField("addedFields", AddedFields);
Report.SetArrayField("removedFields", RemovedFields);
Report.SetArrayField("retypedFields", RetypedFields);

UE_LOGFMT(LogAngelscript, Log, "Schema migration diff ({} to {}): {} preserved, {} added, {} removed, {} retyped.", SourceStruct.GetName(), TargetStruct.GetName(), PreservedFieldCount, AddedFields.Num(), RemovedFields.Num(), RetypedFields.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
