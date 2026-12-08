/**
 * @version v1
 * @summary Renames legacy prefixed UDataTable rows via FDataTableEditorUtils::RenameRow and reports referencing assets needing handle fixup.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorAssetSandbox
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:DataTableAuthoring
 *
 * batch-rename-data-table-rows-with-fixup
 */
/**
 * @begin batch-rename-data-table-rows-with-fixup
 * @summary Strips a deprecated prefix from DataTable row keys inside a transaction and lists package referencers requiring FDataTableRowHandle updates.
 * @topic CodeMode
 */
const FString TargetTablePath = "/Game/Data/Loot/DT_LootEntries.DT_LootEntries";
const FString LegacyPrefix = "OLD_";
const FString ReplacementPrefix = "LOOT_";

UDataTable TargetTable = Cast<UDataTable>(UEditorAssetSubsystem::Get().LoadAsset(TargetTablePath));
if (TargetTable == nullptr)
{
	Throw(FString::Format("Failed to load DataTable: {}", TargetTablePath));
}

TArray<FName> RowNames = TargetTable.GetRowNames();
TSet<FName> ExistingSet;
for (int32 Idx = 0; Idx < RowNames.Num(); ++Idx)
{
	ExistingSet.Add(RowNames[Idx]);
}

FJsonArray RenamedEntries;
FJsonArray CollisionEntries;

FScopedTransaction Transaction(FText::FromString("Batch Rename Legacy DataTable Rows"));
FDataTableEditorUtils::BroadcastPreChange(TargetTable, EDataTableChangeInfo::RowList);
TargetTable.Modify();

for (int32 Idx = 0; Idx < RowNames.Num(); ++Idx)
{
	FName OldRowName = RowNames[Idx];
	FString OldString = OldRowName.ToString();
	if (!OldString.StartsWith(LegacyPrefix))
	{
		continue;
	}

	FString NewString = ReplacementPrefix + OldString.RightChop(LegacyPrefix.Len());
	FName NewRowName = FName(NewString);

	if (ExistingSet.Contains(NewRowName))
	{
		FJsonObject Collision;
		Collision.SetStringField("oldName", OldString);
		Collision.SetStringField("proposedName", NewString);
		CollisionEntries.AddObject(Collision);
		continue;
	}

	if (FDataTableEditorUtils::RenameRow(TargetTable, OldRowName, NewRowName))
	{
		ExistingSet.Remove(OldRowName);
		ExistingSet.Add(NewRowName);

		FJsonObject Entry;
		Entry.SetStringField("oldName", OldString);
		Entry.SetStringField("newName", NewString);
		RenamedEntries.AddObject(Entry);
	}
}

FDataTableEditorUtils::BroadcastPostChange(TargetTable, EDataTableChangeInfo::RowList);
if (RenamedEntries.Num() > 0)
{
	TargetTable.MarkPackageDirty();
}

FAssetRegistryDependencyOptions RefOptions;
RefOptions.bIncludeHardPackageReferences = true;
RefOptions.bIncludeSoftPackageReferences = true;
TArray<FName> ReferencerPackages;
IAssetRegistry::GetReferencers(TargetTable.GetOutermost().GetFName(), RefOptions, ReferencerPackages);

FJsonArray ReferencersJson;
for (int32 RefIdx = 0; RefIdx < ReferencerPackages.Num(); ++RefIdx)
{
	ReferencersJson.AddString(ReferencerPackages[RefIdx].ToString());
}

FJsonObject Report;
Report.SetStringField("tablePath", TargetTablePath);
Report.SetNumberField("renamedCount", RenamedEntries.Num());
Report.SetNumberField("collisionCount", CollisionEntries.Num());
Report.SetNumberField("referencerPackageCount", ReferencerPackages.Num());
Report.SetArrayField("renamedRows", RenamedEntries);
Report.SetArrayField("collisions", CollisionEntries);
Report.SetArrayField("referencerPackages", ReferencersJson);

if (CollisionEntries.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Renamed {} rows with {} name collisions; {} packages reference this table.", RenamedEntries.Num(), CollisionEntries.Num(), ReferencerPackages.Num());
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Renamed {} rows cleanly; {} referencing packages flagged for handle verification.", RenamedEntries.Num(), ReferencerPackages.Num());
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
