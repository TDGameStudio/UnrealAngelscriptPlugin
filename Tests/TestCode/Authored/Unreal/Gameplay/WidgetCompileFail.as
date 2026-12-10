/**
 * @summary Migrated Gameplay WidgetCompileFail scenarios (1 cases).
 * @topic Unreal, Gameplay, GameTest, CompileFail
 */

/**
 * @begin get-widget-from-name-unsupported
 * @summary UUserWidget.GetWidgetFromName is not bound, so this program is rejected. C++ compiles it as the module ASCoverageWidget_GetWidgetFromNameUnsupported and expects the diagnostic to name GetWidgetFromName.
 */
// The isolated failing program: GetWidgetFromName has no script-facing signature.
UWidget LookupNamedWidget(UUserWidget Widget)
{
	return Widget.GetWidgetFromName(n"CoverageLookupText");
}
/** @end */
