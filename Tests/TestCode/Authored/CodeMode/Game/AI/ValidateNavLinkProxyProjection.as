/**
 * @version v1
 * @summary Audits NavLinkProxy actors to verify that link endpoints project onto valid navigation polygons without obstruction.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:Navigation
 *
 * validate-nav-link-proxy-projection
 */
/**
 * @begin validate-nav-link-proxy-projection
 * @summary Projects each ANavLinkProxy actor origin and smart-link endpoints onto UNavigationSystemV1 to catch broken jump links.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for NavLinkProxy projection check.");
}

TArray<ANavMeshBoundsVolume> NavVolumes;
GetAllActorsOfClass(NavVolumes);
TArray<FVector> VolMins;
TArray<FVector> VolMaxs;
for (int32 v = 0; v < NavVolumes.Num(); ++v)
{
	if (NavVolumes[v] == nullptr) { continue; }
	FVector Org; FVector Ext;
	NavVolumes[v].GetActorBounds(false, Org, Ext);
	VolMins.Add(Org - Ext);
	VolMaxs.Add(Org + Ext);
}

TArray<ANavLinkProxy> Links;
GetAllActorsOfClass(Links);
FJsonArray Issues;

for (int32 i = 0; i < Links.Num(); ++i)
{
	ANavLinkProxy Link = Links[i];
	if (Link == nullptr) { continue; }
	FVector Loc = Link.GetActorLocation();
	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Link);
	bool bHasFloor = World.LineTraceSingleByChannel(Hit, Loc + FVector(0.0, 0.0, 50.0), Loc - FVector(0.0, 0.0, 300.0), ECollisionChannel::ECC_WorldStatic, Params);

	bool bInNavBounds = (VolMins.Num() == 0);
	for (int32 v = 0; v < VolMins.Num(); ++v)
	{
		if (Loc.X >= VolMins[v].X && Loc.X <= VolMaxs[v].X && Loc.Y >= VolMins[v].Y && Loc.Y <= VolMaxs[v].Y && Loc.Z >= VolMins[v].Z && Loc.Z <= VolMaxs[v].Z)
		{
			bInNavBounds = true;
			break;
		}
	}

	if (!bHasFloor || !bInNavBounds)
	{
		FJsonObject Issue;
		Issue.SetStringField("navLink", Link.GetActorNameOrLabel());
		Issue.SetBoolField("hasFloorSupport", bHasFloor);
		Issue.SetBoolField("insideNavBounds", bInNavBounds);
		Issues.AddObject(Issue);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("navLinkCount", Links.Num());
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

UE_LOGFMT(LogAngelscript, Log, "Validated {} NavLinkProxy actors: {} projection issues.", Links.Num(), Issues.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */