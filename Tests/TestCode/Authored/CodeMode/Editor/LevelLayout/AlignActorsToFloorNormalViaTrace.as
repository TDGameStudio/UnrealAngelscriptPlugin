/**
 * @version v1
 * @summary Tilts tagged surface-aligned actors so their up axis matches the underlying floor normal while preserving heading.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * align-actors-to-floor-normal-via-trace
 */
/**
 * @begin align-actors-to-floor-normal-via-trace
 * @summary Traces downward beneath SurfaceAligned actors and computes a quaternion alignment from world up to the hit normal.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available.");
}

TArray<AActor> SurfaceActors;
GetAllActorsOfClassWithTag(FName("SurfaceAligned"), SurfaceActors);

int32 AlignedCount = 0;
int32 SkippedSteepCount = 0;
float64 MaxSlopeCosine = 0.5;
FJsonArray AlignedList;

for (int32 Index = 0; Index < SurfaceActors.Num(); ++Index)
{
	AActor Target = SurfaceActors[Index];
	if (Target == nullptr)
	{
		continue;
	}

	FVector Origin = Target.GetActorLocation();
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(Target);

	FHitResult Hit;
	bool bHit = World.LineTraceSingleByChannel(
		Hit,
		Origin + FVector(0.0, 0.0, 100.0),
		Origin - FVector(0.0, 0.0, 2000.0),
		ECollisionChannel::ECC_Visibility,
		Params
	);

	if (!bHit)
	{
		continue;
	}

	FVector Normal = Hit.ImpactNormal.GetSafeNormal();
	float64 UpDot = (Normal).DotProduct(FVector::UpVector);
	if (UpDot < MaxSlopeCosine)
	{
		SkippedSteepCount += 1;
		UE_LOGFMT(LogAngelscript, Warning, "Skipped {} because surface slope exceeds 60 degrees.", Target.GetActorNameOrLabel());
		continue;
	}

	FRotator CurrentRot = Target.GetActorRotation();
	FQuat YawQuat = FRotator(0.0, CurrentRot.Yaw, 0.0).Quaternion();
	FQuat TiltQuat = FQuat::FindBetweenNormals(FVector::UpVector, Normal);
	FRotator FinalRot = (TiltQuat * YawQuat).Rotator();

	Target.Modify();
	{ USceneComponent _Root = Target.GetRootComponent(); if (_Root != nullptr) { FHitResult _Sweep; _Root.SetWorldRotation(FinalRot, false, _Sweep, true); } }
	AlignedCount += 1;

	FJsonObject Entry;
	Entry.SetStringField("actor", Target.GetActorNameOrLabel());
	Entry.SetNumberField("pitch", FinalRot.Pitch);
	Entry.SetNumberField("yaw", FinalRot.Yaw);
	Entry.SetNumberField("roll", FinalRot.Roll);
	AlignedList.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("candidateCount", SurfaceActors.Num());
Report.SetNumberField("alignedCount", AlignedCount);
Report.SetNumberField("skippedSteepCount", SkippedSteepCount);
Report.SetArrayField("alignedActors", AlignedList);

UE_LOGFMT(LogAngelscript, Log, "Aligned {} actors to floor surface normals ({} skipped on steep slopes).", AlignedCount, SkippedSteepCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
