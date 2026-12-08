/**
 * @version v1
 * @summary Sweeps a third-person camera probe sphere behind tagged camera anchors to detect abrupt spring-arm snap-in obstructions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-camera-boom-spring-arm-obstructions
 */
/**
 * @begin check-camera-boom-spring-arm-obstructions
 * @summary Performs backward ECC_Camera sphere sweeps from CameraAnchor actors and flags severe arm-length compression ratios.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world available for camera boom obstruction audit.");
}

TArray<AActor> Anchors;
GetAllActorsOfClassWithTag(FName("CameraAnchor"), Anchors);

const float32 ProbeRadius = 12.0f;
const float64 TargetArmLength = 350.0;
const float64 SevereCompressionRatio = 0.45;
FCollisionShape CameraProbe = FCollisionShape::MakeSphere(ProbeRadius);

int32 ObstructedCount = 0;
int32 SevereSnapCount = 0;
FJsonArray SnapReports;

for (int32 Index = 0; Index < Anchors.Num(); ++Index)
{
	AActor Anchor = Anchors[Index];
	if (Anchor == nullptr)
	{
		continue;
	}

	FVector Pivot = Anchor.GetActorLocation() + FVector(0.0, 0.0, 140.0);
	FVector Backward = -Anchor.GetActorRotation().Vector().GetSafeNormal();
	FVector DesiredCam = Pivot + Backward * TargetArmLength + FVector(0.0, 0.0, 45.0);

	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Anchor);

	FHitResult Hit;
	bool bBlocked = World.SweepSingleByChannel(
		Hit,
		Pivot,
		DesiredCam,
		FQuat::Identity,
		ECollisionChannel::ECC_Camera,
		CameraProbe,
		Params
	);

	if (bBlocked)
	{
		ObstructedCount += 1;
		float64 CompressionRatio = Hit.Distance / TargetArmLength;
		if (CompressionRatio < SevereCompressionRatio)
		{
			SevereSnapCount += 1;
			FJsonObject Item;
			Item.SetStringField("anchor", Anchor.GetActorNameOrLabel());
			Item.SetNumberField("effectiveArmCm", Hit.Distance);
			Item.SetNumberField("compressionRatio", CompressionRatio);
			Item.SetStringField("occluder", Hit.GetActor() != nullptr ? Hit.GetActor().GetActorNameOrLabel() : "Unknown");
			SnapReports.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("anchorsAudited", Anchors.Num());
Report.SetNumberField("obstructedAnchors", ObstructedCount);
Report.SetNumberField("severeSnapCount", SevereSnapCount);
Report.SetArrayField("severeSnaps", SnapReports);

UE_LOGFMT(LogAngelscript, Log, "Camera boom sweep audit checked {} anchors: {} obstructed, {} severe snap-ins.", Anchors.Num(), ObstructedCount, SevereSnapCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
