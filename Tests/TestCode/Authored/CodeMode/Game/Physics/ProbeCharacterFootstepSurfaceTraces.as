/**
 * @version v1
 * @summary Fires downward footstep line traces beneath all active characters to verify physical material hits and valid ground surface resolution.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsQuery
 *
 * probe-footstep-surface-type-traces-under-characters
 */
/**
 * @begin probe-footstep-surface-type-traces-under-characters
 * @summary Executes downward ECC_Visibility line traces with bReturnPhysicalMaterial enabled under each ACharacter to validate footstep hits.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for character footstep surface trace probes.");
}

TArray<ACharacter> Characters;
GetAllActorsOfClass(ACharacter::StaticClass(), Characters);

int32 ProbedCount = 0;
int32 MissingGroundHitCount = 0;
int32 MissingPhysMatCount = 0;
FJsonArray TraceResults;

for (int32 Idx = 0; Idx < Characters.Num(); ++Idx)
{
	ACharacter CharActor = Characters[Idx];
	if (CharActor == nullptr)
	{
		continue;
	}

	ProbedCount++;
	FVector Start = CharActor.GetActorLocation();
	FVector End = Start - FVector(0.0f, 0.0f, 300.0f);

	FCollisionQueryParams Params;
	Params.bTraceComplex = true;
	Params.bReturnPhysicalMaterial = true;
	Params.AddIgnoredActor(CharActor);

	FHitResult Hit;
	bool bHit = World.LineTraceSingleByChannel(Hit, Start, End, ECollisionChannel::ECC_Visibility, Params);

	FJsonObject Entry;
	Entry.SetStringField("character", CharActor.GetActorNameOrLabel());
	Entry.SetBoolField("hitGround", bHit);

	if (!bHit)
	{
		MissingGroundHitCount++;
		Entry.SetStringField("hitActor", "None");
		Entry.SetBoolField("hasPhysMaterial", false);
	}
	else
	{
		AActor HitActor = Hit.GetActor();
		Entry.SetStringField("hitActor", HitActor != nullptr ? HitActor.GetActorNameOrLabel() : "None");
		Entry.SetNumberField("distanceCm", Hit.Distance);
		bool bHasPhysMat = Hit.GetPhysMaterial() != nullptr;
		Entry.SetBoolField("hasPhysMaterial", bHasPhysMat);
		if (!bHasPhysMat)
		{
			MissingPhysMatCount++;
		}
	}

	TraceResults.AddObject(Entry);
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("probedCharacters", ProbedCount);
Report.SetNumberField("missingGroundHits", MissingGroundHitCount);
Report.SetNumberField("missingPhysMaterialHits", MissingPhysMatCount);
Report.SetArrayField("traceResults", TraceResults);

if (MissingGroundHitCount > 0 || MissingPhysMatCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Footstep surface probe found {} airborne/no-hit characters and {} null PhysMaterial hits.", MissingGroundHitCount, MissingPhysMatCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} character footstep traces resolved valid ground hits and PhysicalMaterials.", ProbedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
