/**
 * @version v1
 * @summary Audits active editor level viewports to verify OpenColorIO display profiles are enabled and match the project canonical OCIO asset.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:OpenColorIO
 *
 * check-level-viewport-ocio-profile-consistency
 */
/**
 * @begin check-level-viewport-ocio-profile-consistency
 * @summary Inspects FOpenColorIODisplayConfiguration on all open LevelEditor viewports to flag disabled color management or divergent OCIO configs.
 * @topic CodeMode
 */
int32 ViewportCount = OcioAudit::GetLevelViewportCount();
FJsonArray ViewportDiscrepancies;
FString CanonicalConfigPath = "";
int32 OcioEnabledViewports = 0;

for (int32 ViewportIdx = 0; ViewportIdx < ViewportCount; ++ViewportIdx)
{
	bool bEnabled = OcioAudit::IsViewportOcioEnabled(ViewportIdx);
	FString ConfigPath = OcioAudit::GetViewportOcioConfigPath(ViewportIdx);
	FString SourceSpace = OcioAudit::GetViewportOcioSourceSpace(ViewportIdx);
	FString DestSpace = OcioAudit::GetViewportOcioDestinationSpace(ViewportIdx);

	if (bEnabled)
	{
		OcioEnabledViewports += 1;
		if (CanonicalConfigPath.IsEmpty() && !ConfigPath.IsEmpty())
		{
			CanonicalConfigPath = ConfigPath;
		}
	}

	bool bMismatch = !bEnabled || ConfigPath.IsEmpty() || (!CanonicalConfigPath.IsEmpty() && ConfigPath != CanonicalConfigPath);
	if (bMismatch)
	{
		FJsonObject Entry;
		Entry.SetNumberField("viewportIndex", ViewportIdx);
		Entry.SetBoolField("ocioEnabled", bEnabled);
		Entry.SetStringField("configPath", ConfigPath);
		Entry.SetStringField("sourceColorSpace", SourceSpace);
		Entry.SetStringField("destinationColorSpace", DestSpace);
		ViewportDiscrepancies.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetNumberField("totalLevelViewports", ViewportCount);
Report.SetNumberField("ocioEnabledViewports", OcioEnabledViewports);
Report.SetStringField("canonicalConfigPath", CanonicalConfigPath);
Report.SetNumberField("discrepancyCount", ViewportDiscrepancies.Num());
Report.SetArrayField("viewportDiscrepancies", ViewportDiscrepancies);

if (ViewportDiscrepancies.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Viewport OCIO audit flagged {} of {} viewports with disabled or mismatched OCIO profiles.", ViewportDiscrepancies.Num(), ViewportCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} level viewports share consistent OCIO profile: {}.", ViewportCount, CanonicalConfigPath);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
