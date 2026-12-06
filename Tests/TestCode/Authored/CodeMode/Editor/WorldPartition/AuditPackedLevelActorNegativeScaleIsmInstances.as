/**
 * @version v1
 * @summary Detects negative-scale or inverted-winding ISM instances inside APackedLevelActor components.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:SupportedNow
 * @topic Cap:ActorScene
 *
 * audit-packed-level-actor-negative-scale-ism-instances
 */
/**
 * @begin audit-packed-level-actor-negative-scale-ism-instances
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

		int32 InstanceCount = Ism.GetInstanceCount();
		int32 CompNegCount = 0;
		int32 CompInvertedCount = 0;

		for (int32 InstIdx = 0; InstIdx < InstanceCount; ++InstIdx)
		{
			AuditedInstances += 1;
			FTransform InstXform;
			if (!Ism.GetInstanceTransform(InstIdx, InstXform, false))
			{
				continue;
			}

			FVector Scale = InstXform.GetScale3D();
			bool bHasNegAxis = Scale.X < 0.0 || Scale.Y < 0.0 || Scale.Z < 0.0;
			float64 ScaleProduct = Scale.X * Scale.Y * Scale.Z;
			bool bInverted = ScaleProduct < 0.0;

			if (bHasNegAxis)
			{
				CompNegCount += 1;
				NegativeScaleCount += 1;
			}
			if (bInverted)
			{
				CompInvertedCount += 1;
				InvertedWindingCount += 1;
			}
		}

		if (CompNegCount > 0)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", Pack.GetActorNameOrLabel());
			Entry.SetStringField("component", f"{Ism.GetName()}");
			Entry.SetStringField("staticMesh", Ism.StaticMesh != nullptr ? f"{Ism.StaticMesh.GetName()}" : "None");
			Entry.SetNumberField("totalInstances", InstanceCount);
			Entry.SetNumberField("negativeScaleInstances", CompNegCount);
			Entry.SetNumberField("invertedWindingInstances", CompInvertedCount);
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
	Warning(f"Found {NegativeScaleCount} negative-scale ISM instances ({InvertedWindingCount} inverted winding) inside PackedLevelActors.");
}
else
{
	Log(f"Verified {AuditedInstances} PackedLevelActor ISM instances with zero negative scale axes.");
}
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
