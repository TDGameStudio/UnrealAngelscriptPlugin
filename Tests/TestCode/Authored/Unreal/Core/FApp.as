/**
 * @summary FApp host API observes merged from Bindings leftovers.
 * @topic Unreal, CoreStructs, PlatformAndIO, GameTest
 */

/**
 * @begin can-ever-render
 * @summary returns a new FString and does not own engine identity.
 */
bool ObserveCanEverRenderNominal(bool bExpectCanRender)
{
	return FApp::CanEverRender() == bExpectCanRender;
}
/** @end */

/**
 * @begin get-project-name
 * @summary returns a new FString and does not own engine identity.
 */
bool ObserveGetProjectNameNominal()
{
	FString First = FApp::GetProjectName();
	FString Second = FApp::GetProjectName();
	return First == Second && First.Len() > 0;
}
/** @end */
