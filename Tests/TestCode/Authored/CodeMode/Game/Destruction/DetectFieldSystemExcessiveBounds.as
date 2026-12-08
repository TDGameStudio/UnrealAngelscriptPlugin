/**
 * @version v1
 * @summary Detects active FieldSystem actors with excessive world-space bounding extents that inadvertently affect distant Chaos destruction clusters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * detect-field-system-excessive-world-bound-extents
 */
/**
 * @begin detect-field-system-excessive-world-bound-extents
 * @summary Scans UFieldSystemComponent bounding spheres and box extents in the active world to catch oversized or unscaled field volumes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for FieldSystem bounding extent audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

float32 MaxAllowedExtentCm = 5000.0f;
int32 AuditedFields = 0;
int32 OversizedCount = 0;
FJsonArray OversizedFields;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UFieldSystemComponent> FieldComps;
	Actor.GetComponentsByClass(FieldComps);
	for (int32 CompIdx = 0; CompIdx < FieldComps.Num(); ++CompIdx)
	{
		UFieldSystemComponent FieldComp = FieldComps[CompIdx];
		if (FieldComp == nullptr)
		{
			continue;
		}

		AuditedFields++;
		FVector Extent = FieldComp.GetBoundsExtent();
		float32 MaxAxis = FMath::Max(Extent.X, FMath::Max(Extent.Y, Extent.Z));
		FVector Scale = Actor.GetActorScale3D();
		bool bZeroScale = Scale.X <= 0.001f || Scale.Y <= 0.001f || Scale.Z <= 0.001f;

		if (MaxAxis > MaxAllowedExtentCm || bZeroScale)
		{
			OversizedCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", FieldComp.GetName()));
			Item.SetNumberField("maxExtentCm", MaxAxis);
			Item.SetNumberField("boundsRadiusCm", FieldComp.GetBoundsRadius());
			Item.SetBoolField("degenerateScale", bZeroScale);
			OversizedFields.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedFields", AuditedFields);
Report.SetNumberField("oversizedOrDegenerateCount", OversizedCount);
Report.SetArrayField("oversizedFields", OversizedFields);

if (OversizedCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} FieldSystem components with extents above {} cm or degenerate scale.", OversizedCount, MaxAllowedExtentCm);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} FieldSystem components have bounded world extents.", AuditedFields);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
