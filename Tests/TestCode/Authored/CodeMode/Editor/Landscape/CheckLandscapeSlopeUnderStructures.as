/**
 * @version v1
 * @summary Evaluates terrain slope under placed building footprints by sampling four landscape corners to flag steep slope violations.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-landscape-slope-under-structures
 */
/**
 * @begin check-landscape-slope-under-structures
 * @summary Samples ALandscapeProxy::GetHeightAtLocation at four footprint corners around actors tagged StructureFootprint and flags locations exceeding 20 degrees of terrain slope.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active world bound for landscape slope audit.");
}

TArray<ALandscapeProxy> Landscapes;
GetAllActorsOfClass(Landscapes);

TArray<AActor> Structures;
GetAllActorsOfClassWithTag(FName("StructureFootprint"), Structures);

const float64 MaxAllowedSlopeDeg = 20.0;
const float64 SampleRadiusCm = 250.0;
FJsonArray Violations;
int32 AuditedCount = 0;

for (int32 Index = 0; Index < Structures.Num(); ++Index)
{
	AActor Structure = Structures[Index];
	if (Structure == nullptr)
	{
		continue;
	}

	FVector Center = Structure.GetActorLocation();
	TArray<FVector> SamplePoints;
	SamplePoints.Add(FVector(Center.X - SampleRadiusCm, Center.Y - SampleRadiusCm, Center.Z));
	SamplePoints.Add(FVector(Center.X + SampleRadiusCm, Center.Y - SampleRadiusCm, Center.Z));
	SamplePoints.Add(FVector(Center.X - SampleRadiusCm, Center.Y + SampleRadiusCm, Center.Z));
	SamplePoints.Add(FVector(Center.X + SampleRadiusCm, Center.Y + SampleRadiusCm, Center.Z));

	float64 MinZ = 100000000.0;
	float64 MaxZ = -100000000.0;
	int32 ValidSamples = 0;

	for (int32 PtIdx = 0; PtIdx < SamplePoints.Num(); ++PtIdx)
	{
		FVector Pt = SamplePoints[PtIdx];
		FHitResult GroundHit;
		FCollisionQueryParams TraceParams;
		TraceParams.AddIgnoredActor(Structure);
		FVector TraceStart = FVector(Pt.X, Pt.Y, Pt.Z + 2000.0);
		FVector TraceEnd = FVector(Pt.X, Pt.Y, Pt.Z - 2000.0);
		if (World.LineTraceSingleByChannel(GroundHit, TraceStart, TraceEnd, ECollisionChannel::ECC_Visibility, TraceParams))
		{
			float64 Z = GroundHit.ImpactPoint.Z;
			MinZ = FMath::Min(MinZ, Z);
			MaxZ = FMath::Max(MaxZ, Z);
			ValidSamples += 1;
		}
	}

	if (ValidSamples < 4)
	{
		continue;
	}

	AuditedCount += 1;
	float64 HeightDiff = MaxZ - MinZ;
	float64 DiagonalRun = SampleRadiusCm * 2.0 * 1.41421356;
	float64 SlopeDeg = FMath::RadiansToDegrees(FMath::Atan2(HeightDiff, DiagonalRun));

	if (SlopeDeg > MaxAllowedSlopeDeg)
	{
		FJsonObject Violation;
		Violation.SetStringField("label", Structure.GetActorNameOrLabel());
		Violation.SetNumberField("slopeDegrees", SlopeDeg);
		Violation.SetNumberField("heightDifferentialCm", HeightDiff);
		Violations.AddObject(Violation);
	}
}

FJsonObject Report;
Report.SetStringField("worldName", FString::Format("{}", World.GetName()));
Report.SetNumberField("maxAllowedSlopeDeg", MaxAllowedSlopeDeg);
Report.SetNumberField("auditedStructures", AuditedCount);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

if (Violations.Num() > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} structures placed on slopes steeper than {} degrees.", Violations.Num(), MaxAllowedSlopeDeg);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} structure footprints with zero slope violations.", AuditedCount);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
