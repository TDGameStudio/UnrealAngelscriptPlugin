/**
 * @version v1
 * @summary Queries FGlobalTabmanager to enumerate all open nomad and major editor tabs, classify docked versus floating state, and detect tab clutter.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:EditorWorkflow
 *
 * inspect-global-tab-manager-open-nomad-tabs
 */
/**
 * @begin inspect-global-tab-manager-open-nomad-tabs
 * @summary Probes standard UE5 nomad tab IDs through FGlobalTabmanager and reports open, foreground, and floating tab counts.
 * @topic CodeMode
 */
TArray<FName> KnownNomadTabIds;
KnownNomadTabIds.Add(n"OutputLog");
KnownNomadTabIds.Add(n"MessageLog");
KnownNomadTabIds.Add(n"ContentBrowserTab1");
KnownNomadTabIds.Add(n"ProjectSettings");
KnownNomadTabIds.Add(n"EditorSettings");
KnownNomadTabIds.Add(n"PluginsEditor");
KnownNomadTabIds.Add(n"SessionFrontend");
KnownNomadTabIds.Add(n"DeviceManager");
KnownNomadTabIds.Add(n"ReferenceViewer");
KnownNomadTabIds.Add(n"SizeMap");

FJsonArray OpenTabs;
int32 OpenCount = 0;
int32 FloatingCount = 0;

for (int32 Idx = 0; Idx < KnownNomadTabIds.Num(); ++Idx)
{
	FName TabId = KnownNomadTabIds[Idx];
	FEditorTabInfo TabInfo;
	if (!EditorTabManager::FindLiveTab(TabId, TabInfo))
	{
		continue;
	}

	OpenCount += 1;
	if (TabInfo.bIsFloatingWindow)
	{
		FloatingCount += 1;
	}

	FJsonObject Item;
	Item.SetStringField("tabId", TabId.ToString());
	Item.SetStringField("label", TabInfo.TabLabel);
	Item.SetBoolField("isForeground", TabInfo.bIsForeground);
	Item.SetBoolField("isFloatingWindow", TabInfo.bIsFloatingWindow);
	OpenTabs.AddObject(Item);
}

FJsonObject Report;
Report.SetNumberField("probedTabCount", KnownNomadTabIds.Num());
Report.SetNumberField("openNomadTabCount", OpenCount);
Report.SetNumberField("floatingTabCount", FloatingCount);
Report.SetArrayField("openTabs", OpenTabs);

Log(f"Inspected FGlobalTabmanager: {OpenCount}/{KnownNomadTabIds.Num()} probed nomad tabs open ({FloatingCount} floating).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
