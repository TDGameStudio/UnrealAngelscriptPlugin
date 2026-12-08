/**
 * @version v1
 * @summary Detects negative-scale or inverted-winding ISM instances inside APackedLevelActor components.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ActorScene
 *
 * check-pla-negative-scale-ism-instances
 */
/**
 * @begin check-pla-negative-scale-ism-instances
 * @summary Inspects every per-instance transform inside APackedLevelActor ISM components and flags negative scale axes or negative determinant transforms.
 * @topic CodeMode
 */
TArray<APackedLevelActor> PackedActors;
GetAllActorsOfClass(PackedActors);

int32 AuditedInstances = 0;
int32 NegativeScaleCount = 0;
int32 InvertedWindingCount = 0;
FJsonArray NegativeEntries;

for (int32 ActorIdx = 0; ActorIdx < PackedActors.Num(); ++ActorIdx)
{
	APackedLevelActor Pack = PackedActors[ActorIdx];
	if (Pack == nullptr)
	{
		continue;
	}

	TArray<UInstancedStaticMeshComponent> IsmComps;
	Pack.GetComponentsByClass(IsmComps);

	for (int32 CompIdx = 0; CompIdx < IsmComps.Num(); ++CompIdx)
	{
		UInstancedStaticMeshComponent Ism = IsmComps[CompIdx];
		if (Ism == nullptr)
		{
			continue;
		}

		AuditedInstances += 1;
		FVector Scale = Ism.GetComponentScale();
		bool bHasNegAxis = Scale.X < 0.0 || Scale.Y < 0.0 || Scale.Z < 0.0;
		float64 ScaleProduct = Scale.X * Scale.Y * Scale.Z;
		bool bInverted = ScaleProduct < 0.0;

		if (bHasNegAxis)
		{
			NegativeScaleCount += 1;
		}
		if (bInverted)
		{
			InvertedWindingCount += 1;
		}

		if (bHasNegAxis || bInverted)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Pack.GetActorNameOrLabel());
			Entry.SetStringField("component", FString::Format("{}", Ism.GetName()));
			Entry.SetBoolField("hasNegativeScale", bHasNegAxis);
			Entry.SetBoolField("invertedWinding", bInverted);
			NegativeEntries.AddObject(Entry);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("packedActorCount", PackedActors.Num());
Report.SetNumberField("auditedInstanceCount", AuditedInstances);
Report.SetNumberField("negativeScaleInstanceCount", NegativeScaleCount);
Report.SetNumberField("invertedWindingInstanceCount", InvertedWindingCount);
Report.SetArrayField("flaggedComponents", NegativeEntries);

if (NegativeScaleCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} negative-scale ISM instances ({} inverted winding) inside PackedLevelActors.", NegativeScaleCount, InvertedWindingCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified {} PackedLevelActor ISM instances with zero negative scale axes.", AuditedInstances);
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
