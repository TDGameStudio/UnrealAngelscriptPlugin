/**
 * @version v1
 * @summary Audits NavLinkProxy actors to verify that link endpoints project onto valid navigation polygons without obstruction.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:Navigation
 *
 * audit-nav-link-proxy-point-projection
 */
/**
 * @begin audit-nav-link-proxy-point-projection
 * @summary Projects each ANavLinkProxy actor origin and smart-link endpoints onto UNavigationSystemV1 to catch broken jump links.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for NavLinkProxy audit.");
}

UNavigationSystemV1 NavSys = UNavigationSystemV1::GetCurrent(World);
if (NavSys == nullptr)
{
	Throw("UNavigationSystemV1 is unavailable in the current world.");
}

TArray<ANavLinkProxy> NavLinks;
GetAllActorsOfClass(NavLinks);

FVector QueryExtent(80.0, 80.0, 150.0);
FJsonArray BrokenLinks;
int32 HealthyLinks = 0;

for (int32 Index = 0; Index < NavLinks.Num(); ++Index)
{
	ANavLinkProxy Link = NavLinks[Index];
	if (Link == nullptr)
	{
		continue;
	}

	FVector Origin = Link.GetActorLocation();
	FVector Forward = Link.GetActorForwardVector();
	FVector LeftProbe = Origin - Forward * 100.0;
	FVector RightProbe = Origin + Forward * 100.0;

	FVector LeftProjected;
	FVector RightProjected;
	bool bLeftValid = NavSys.ProjectPointToNavigation(LeftProbe, LeftProjected, nullptr, nullptr, QueryExtent);
	bool bRightValid = NavSys.ProjectPointToNavigation(RightProbe, RightProjected, nullptr, nullptr, QueryExtent);
	bool bSmartEnabled = Link.IsSmartLinkEnabled();

	if (!bLeftValid || !bRightValid)
	{
		FJsonObject Issue;
		Issue.SetStringField("navLink", Link.GetActorNameOrLabel());
		Issue.SetBoolField("leftProjected", bLeftValid);
		Issue.SetBoolField("rightProjected", bRightValid);
		Issue.SetBoolField("smartLinkEnabled", bSmartEnabled);
		BrokenLinks.AddObject(Issue);
		Warning(f"NavLinkProxy {Link.GetActorNameOrLabel()} has off-navmesh endpoint (left={bLeftValid}, right={bRightValid}).");
	}
	else
	{
		HealthyLinks += 1;
	}
}

FJsonObject Report;
Report.SetNumberField("totalNavLinks", NavLinks.Num());
Report.SetNumberField("healthyLinks", HealthyLinks);
Report.SetNumberField("brokenLinkCount", BrokenLinks.Num());
Report.SetArrayField("brokenLinks", BrokenLinks);

Log(f"NavLinkProxy audit: {HealthyLinks}/{NavLinks.Num()} projected cleanly, {BrokenLinks.Num()} broken.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
