/**
 * @version v1
 * @summary Arranges tagged ring-member actors evenly around a circular perimeter and rotates each actor to face the center.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * arrange-actors-in-circular-ring
 */
/**
 * @begin arrange-actors-in-circular-ring
 * @summary Computes the ring center from an optional RingCenter anchor or actor centroid, places RingMember actors at uniform angular intervals, and faces them inward.
 * @topic CodeMode
 */
TArray<AActor> RingMembers;
GetAllActorsOfClassWithTag(FName("RingMember"), RingMembers);

TArray<AActor> CenterAnchors;
GetAllActorsOfClassWithTag(FName("RingCenter"), CenterAnchors);

FVector RingOrigin = FVector::ZeroVector;
if (CenterAnchors.Num() > 0 && CenterAnchors[0] != nullptr)
{
	RingOrigin = CenterAnchors[0].GetActorLocation();
}
else if (RingMembers.Num() > 0)
{
	for (int32 Index = 0; Index < RingMembers.Num(); ++Index)
	{
		if (RingMembers[Index] != nullptr)
		{
			RingOrigin += RingMembers[Index].GetActorLocation();
		}
	}
	RingOrigin /= float64(RingMembers.Num());
}

float64 RadiusCm = 600.0;
int32 PlacedCount = 0;
FJsonArray Placements;

if (RingMembers.Num() > 0)
{
	float64 AngleStepRad = (2.0 * 3.141592653589793) / float64(RingMembers.Num());
	for (int32 Index = 0; Index < RingMembers.Num(); ++Index)
	{
		AActor Member = RingMembers[Index];
		if (Member == nullptr)
		{
			continue;
		}

		float64 AngleRad = AngleStepRad * float64(Index);
		FVector NewLoc(
			RingOrigin.X + FMath::Cos(AngleRad) * RadiusCm,
			RingOrigin.Y + FMath::Sin(AngleRad) * RadiusCm,
			RingOrigin.Z
		);

		FVector ToCenter = (RingOrigin - NewLoc).GetSafeNormal();
		FRotator FacingRot = ToCenter.Rotation();
		FacingRot.Pitch = 0.0;
		FacingRot.Roll = 0.0;

		Member.Modify();
		{ USceneComponent _Root = Member.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldLocation(NewLoc, false, _Sweep, true); _Root.SetWorldRotation(FacingRot, false, _Sweep, true); } }
		PlacedCount += 1;

		FJsonObject Item;
		Item.SetStringField("actor", Member.GetActorNameOrLabel());
		Item.SetNumberField("yawDeg", FacingRot.Yaw);
		Placements.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("radiusCm", RadiusCm);
Report.SetNumberField("placedCount", PlacedCount);
Report.SetArrayField("placements", Placements);

UE_LOGFMT(LogAngelscript, Log, "Arranged {} RingMember actors in a {} cm circular ring facing inward.", PlacedCount, RadiusCm);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
