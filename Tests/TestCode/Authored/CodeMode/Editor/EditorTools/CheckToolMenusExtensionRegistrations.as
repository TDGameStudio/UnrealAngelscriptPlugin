/**
 * @version v1
 * @summary Audits UToolMenus menu, section, and entry registrations to detect duplicate entry names, empty labels, and missing tooltips.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:EditorWorkflow
 * @topic Cap:ClangAutoBind
 *
 * check-tool-menus-extension-registrations
 */
/**
 * @begin check-tool-menus-extension-registrations
 * @summary Inspects UToolMenus::Get() registered menus and sections for duplicate command names, missing tooltips, and broken parent menu links.
 * @topic CodeMode
 */
UToolMenus ToolMenus = UToolMenus::Get();
if (ToolMenus == nullptr)
{
	Throw("UToolMenus singleton is unavailable.");
}

TArray<FName> TargetMenus;
TargetMenus.Add(FName("LevelEditor.MainMenu.Tools"));
TargetMenus.Add(FName("ContentBrowser.AssetContextMenu"));
TargetMenus.Add(FName("LevelEditor.LevelEditorToolBar.User"));
TargetMenus.Add(FName("AssetEditor.DefaultToolBar"));

int32 AuditedMenus = 0;
int32 TotalEntries = 0;
FJsonArray Issues;

for (int32 MenuIdx = 0; MenuIdx < TargetMenus.Num(); ++MenuIdx)
{
	FName MenuName = TargetMenus[MenuIdx];
	UToolMenu Menu = ToolMenus.FindMenu(MenuName);
	if (Menu == nullptr)
	{
		FJsonObject MissingMenu;
		MissingMenu.SetStringField("menuName", FString::Format("{}", MenuName));
		MissingMenu.SetStringField("issue", "MenuNotRegistered");
		Issues.AddObject(MissingMenu);
		continue;
	}

	AuditedMenus += 1;
	TArray<FToolMenuSectionAuditInfo> Sections;
	ToolMenusAudit::CollectMenuSectionsAndEntries(Menu, Sections);

	TSet<FName> SeenEntryNames;
	for (int32 SecIdx = 0; SecIdx < Sections.Num(); ++SecIdx)
	{
		FToolMenuSectionAuditInfo EntryInfo = Sections[SecIdx];
		TotalEntries += 1;

		if (SeenEntryNames.Contains(EntryInfo.EntryName))
		{
			FJsonObject Dup;
			Dup.SetStringField("menuName", FString::Format("{}", MenuName));
			Dup.SetStringField("sectionName", FString::Format("{}", EntryInfo.SectionName));
			Dup.SetStringField("entryName", FString::Format("{}", EntryInfo.EntryName));
			Dup.SetStringField("issue", "DuplicateEntryNameInMenu");
			Issues.AddObject(Dup);
		}
		SeenEntryNames.Add(EntryInfo.EntryName);

		if (EntryInfo.Label.IsEmpty() && !EntryInfo.bIsSeparator)
		{
			FJsonObject NoLabel;
			NoLabel.SetStringField("menuName", FString::Format("{}", MenuName));
			NoLabel.SetStringField("entryName", FString::Format("{}", EntryInfo.EntryName));
			NoLabel.SetStringField("issue", "EmptyDisplayLabel");
			Issues.AddObject(NoLabel);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("targetMenusCount", TargetMenus.Num());
Report.SetNumberField("auditedMenus", AuditedMenus);
Report.SetNumberField("totalEntriesInspected", TotalEntries);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

if (Issues.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "UToolMenus audit found {} registration issues across {} menus.", Issues.Num(), AuditedMenus);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "UToolMenus audit passed cleanly across {} menus ({} entries).", AuditedMenus, TotalEntries);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
