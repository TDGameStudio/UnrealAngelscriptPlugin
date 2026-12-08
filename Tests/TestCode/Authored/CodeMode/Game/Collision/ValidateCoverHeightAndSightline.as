/**
 * @version v1
 * @summary Validates tactical cover geometry by firing crouch-height and standing-height traces across each cover marker.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * validate-cover-height-and-sightline
 */
/**
 * @begin validate-cover-height-and-sightline
 * @summary Tests TacticalCover actors with low-crouch and standing eye-height line traces to confirm cover protection and over-cover fire lanes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for tactical cover height audit.");
}

TArray<AActor> CoverActors;
GetAllActorsOfClassWithTag(FName("TacticalCover"), CoverActors);

const float64 CrouchHeightCm = 85.0;
const float64 StandFireHeightCm = 155.0;
const float64 TraceHalfSpanCm = 120.0;

int32 ValidWaistCover = 0;
int32 FullHeightCover = 0;
int32 BrokenLowCover = 0;
FJsonArray CoverResults;

for (int32 Index = 0; Index < CoverActors.Num(); ++Index)
{
	AActor Cover = CoverActors[Index];
	if (Cover == nullptr)
	{
		continue;
	}

	FVector Base = Cover.GetActorLocation();
	FVector Forward = Cover.GetActorRotation().Vector().GetSafeNormal();
	FCollisionQueryParams Params;

	FHitResult LowHit;
	bool bBlocksCrouch = World.LineTraceSingleByChannel(
		LowHit,
		Base + FVector(0.0, 0.0, CrouchHeightCm) - Forward * TraceHalfSpanCm,
		Base + FVector(0.0, 0.0, CrouchHeightCm) + Forward * TraceHalfSpanCm,
		ECollisionChannel::ECC_Visibility,
		Params
	);

	FHitResult HighHit;
	bool bBlocksStand = World.LineTraceSingleByChannel(
		HighHit,
		Base + FVector(0.0, 0.0, StandFireHeightCm) - Forward * TraceHalfSpanCm,
		Base + FVector(0.0, 0.0, StandFireHeightCm) + Forward * TraceHalfSpanCm,
		ECollisionChannel::ECC_Visibility,
		Params
	);

	FString Classification = "BrokenLowCover";
	if (bBlocksCrouch && !bBlocksStand)
	{
		ValidWaistCover += 1;
		Classification = "WaistHighCover";
	}
	else if (bBlocksCrouch && bBlocksStand)
	{
		FullHeightCover += 1;
		Classification = "FullHeightCover";
	}
	else
	{
		BrokenLowCover += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("cover", Cover.GetActorNameOrLabel());
	Entry.SetStringField("classification", Classification);
	Entry.SetBoolField("blocksCrouch", bBlocksCrouch);
	Entry.SetBoolField("blocksStandingFire", bBlocksStand);
	CoverResults.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("coverAudited", CoverActors.Num());
Report.SetNumberField("waistHighCover", ValidWaistCover);
Report.SetNumberField("fullHeightCover", FullHeightCover);
Report.SetNumberField("brokenLowCover", BrokenLowCover);
Report.SetArrayField("results", CoverResults);

UE_LOGFMT(LogAngelscript, Log, "Tactical cover audit: {} waist-high, {} full-height, {} broken.", ValidWaistCover, FullHeightCover, BrokenLowCover);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
