/**
 * @version v1
 * @summary Verifies AI patrol waypoint chains have unobstructed capsule sweep corridors between consecutive patrol nodes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * verify-ai-patrol-waypoint-connectivity
 */
/**
 * @begin verify-ai-patrol-waypoint-connectivity
 * @summary Sweeps an AI agent capsule between consecutive PatrolWaypoint tagged actors and reports blocked patrol links.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for AI patrol waypoint connectivity audit.");
}

TArray<AActor> Waypoints;
GetAllActorsOfClassWithTag(FName("PatrolWaypoint"), Waypoints);

const float32 AgentRadius = 38.0f;
const float32 AgentHalfHeight = 90.0f;
FCollisionShape AgentCapsule = FCollisionShape::MakeCapsule(AgentRadius, AgentHalfHeight);

int32 LinksTested = 0;
int32 BlockedLinks = 0;
FJsonArray BrokenLinks;

for (int32 Index = 0; Index + 1 < Waypoints.Num(); ++Index)
{
	AActor FromNode = Waypoints[Index];
	AActor ToNode = Waypoints[Index + 1];
	if (FromNode == nullptr || ToNode == nullptr)
	{
		continue;
	}

	LinksTested += 1;
	FVector Start = FromNode.GetActorLocation() + FVector(0.0, 0.0, float64(AgentHalfHeight) + 15.0);
	FVector End = ToNode.GetActorLocation() + FVector(0.0, 0.0, float64(AgentHalfHeight) + 15.0);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(FromNode);
	Params.AddIgnoredActor(ToNode);

	FHitResult Hit;
	bool bBlocked = World.SweepSingleByChannel(
		Hit,
		Start,
		End,
		FQuat::Identity,
		ECollisionChannel::ECC_Pawn,
		AgentCapsule,
		Params
	);

	if (bBlocked)
	{
		BlockedLinks += 1;
		FJsonObject Link;
		Link.SetStringField("from", FromNode.GetActorNameOrLabel());
		Link.SetStringField("to", ToNode.GetActorNameOrLabel());
		Link.SetNumberField("blockedAtDistance", Hit.Distance);
		Link.SetStringField("blocker", Hit.GetActor() != nullptr ? Hit.GetActor().GetActorNameOrLabel() : "Unknown");
		BrokenLinks.AddObject(Link);
	}
}

FJsonObject Report;
Report.SetNumberField("waypointsFound", Waypoints.Num());
Report.SetNumberField("linksTested", LinksTested);
Report.SetNumberField("blockedLinks", BlockedLinks);
Report.SetArrayField("brokenLinks", BrokenLinks);

UE_LOGFMT(LogAngelscript, Log, "AI patrol connectivity audit tested {} links: {} blocked.", LinksTested, BlockedLinks);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
