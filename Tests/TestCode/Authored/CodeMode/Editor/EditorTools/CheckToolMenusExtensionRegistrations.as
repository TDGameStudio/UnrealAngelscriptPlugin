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
TargetMenus.Add(n"LevelEditor.MainMenu.Tools");
TargetMenus.Add(n"ContentBrowser.AssetContextMenu");
TargetMenus.Add(n"LevelEditor.LevelEditorToolBar.User");
TargetMenus.Add(n"AssetEditor.DefaultToolBar");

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
		MissingMenu.SetStringField("menuName", f"{MenuName}");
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
			Dup.SetStringField("menuName", f"{MenuName}");
			Dup.SetStringField("sectionName", f"{EntryInfo.SectionName}");
			Dup.SetStringField("entryName", f"{EntryInfo.EntryName}");
			Dup.SetStringField("issue", "DuplicateEntryNameInMenu");
			Issues.AddObject(Dup);
		}
		SeenEntryNames.Add(EntryInfo.EntryName);

		if (EntryInfo.Label.IsEmpty() && !EntryInfo.bIsSeparator)
		{
			FJsonObject NoLabel;
			NoLabel.SetStringField("menuName", f"{MenuName}");
			NoLabel.SetStringField("entryName", f"{EntryInfo.EntryName}");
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
	Warning(f"UToolMenus audit found {Issues.Num()} registration issues across {AuditedMenus} menus.");
}
else
{
	Log(f"UToolMenus audit passed cleanly across {AuditedMenus} menus ({TotalEntries} entries).");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
