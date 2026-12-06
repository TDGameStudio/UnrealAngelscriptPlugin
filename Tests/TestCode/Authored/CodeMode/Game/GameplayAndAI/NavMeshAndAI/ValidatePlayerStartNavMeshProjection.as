/**
 * @version v1
 * @summary Validates that every PlayerStart actor projects cleanly onto the navigation mesh with safe vertical clearance.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:Navigation
 *
 * validate-player-start-navmesh-projection
 */
/**
 * @begin validate-player-start-navmesh-projection
 * @summary Audits all APlayerStart actors for navmesh projection and overhead capsule clearance to prevent invalid spawns.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for PlayerStart navmesh validation.");
}

UNavigationSystemV1 NavSys = UNavigationSystemV1::GetCurrent(World);
if (NavSys == nullptr)
{
	Throw("UNavigationSystemV1 is not initialized in the current world.");
}

TArray<APlayerStart> PlayerStarts;
GetAllActorsOfClass(PlayerStarts);

FVector ProjectionExtent(60.0, 60.0, 150.0);
FJsonArray InvalidStarts;
int32 ValidCount = 0;

for (int32 Index = 0; Index < PlayerStarts.Num(); ++Index)
{
	APlayerStart StartActor = PlayerStarts[Index];
	if (StartActor == nullptr)
	{
		continue;
	}

	FVector Origin = StartActor.GetActorLocation();
	FVector Projected;
	bool bProjected = NavSys.ProjectPointToNavigation(Origin, Projected, nullptr, nullptr, ProjectionExtent);

	FHitResult HeadHit;
	FVector HeadCheckEnd = Origin + FVector(0.0, 0.0, 180.0);
	bool bHeadBlocked = System::LineTraceSingleByChannel(Origin, HeadCheckEnd, ECollisionChannel::ECC_Visibility, HeadHit);

	if (!bProjected || bHeadBlocked)
	{
		FJsonObject Issue;
		Issue.SetStringField("playerStart", StartActor.GetActorNameOrLabel());
		Issue.SetBoolField("onNavMesh", bProjected);
		Issue.SetBoolField("headroomBlocked", bHeadBlocked);
		Issue.SetNumberField("x", Origin.X);
		Issue.SetNumberField("y", Origin.Y);
		Issue.SetNumberField("z", Origin.Z);
		if (bProjected)
		{
			Issue.SetNumberField("navOffsetZ", Origin.Z - Projected.Z);
		}
		InvalidStarts.AddObject(Issue);
		Warning(f"PlayerStart {StartActor.GetActorNameOrLabel()} failed nav/clearance check (onNav={bProjected}, blocked={bHeadBlocked}).");
	}
	else
	{
		ValidCount += 1;
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("totalPlayerStarts", PlayerStarts.Num());
Report.SetNumberField("validCount", ValidCount);
Report.SetNumberField("invalidCount", InvalidStarts.Num());
Report.SetArrayField("invalidPlayerStarts", InvalidStarts);

Log(f"PlayerStart navmesh validation: {ValidCount}/{PlayerStarts.Num()} valid, {InvalidStarts.Num()} flagged.");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
