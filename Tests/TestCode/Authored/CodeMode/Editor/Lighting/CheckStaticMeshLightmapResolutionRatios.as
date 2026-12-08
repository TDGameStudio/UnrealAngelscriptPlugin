/**
 * @version v1
 * @summary Audits static mesh lightmap resolution against world-space surface area to detect over-allocated or starved lightmaps.
 * @topic CodeMode
 * @topic CodeModeEditor
 * @topic Status:PendingBind
 * @topic Fixture:EditorSceneLevel
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:LightingBake
 *
 * check-static-mesh-lightmap-resolution-ratios
 */
/**
 * @begin check-static-mesh-lightmap-resolution-ratios
 * @summary Computes effective texel density per meter for each static StaticMeshComponent and flags outliers outside target lightmap density bounds.
 * @topic CodeMode
 */
const float MinTexelsPerMeter = 4.0f;
const float MaxTexelsPerMeter = 64.0f;

TArray<AStaticMeshActor> MeshActors;
GetAllActorsOfClass(MeshActors);

int32 AuditedStaticMeshes = 0;
int32 OverAllocatedCount = 0;
int32 StarvedCount = 0;
int32 NonPowerOfTwoCount = 0;
FJsonArray OutlierEntries;

for (int32 Index = 0; Index < MeshActors.Num(); ++Index)
{
	AStaticMeshActor MeshActor = MeshActors[Index];
	if (MeshActor == nullptr || MeshActor.IsHidden())
	{
		continue;
	}

	UStaticMeshComponent Comp = MeshActor.StaticMeshComponent;
	if (Comp == nullptr || Comp.Mobility != EComponentMobility::Static)
	{
		continue;
	}

	UStaticMesh Asset = Comp.StaticMesh;
	if (Asset == nullptr)
	{
		continue;
	}

	AuditedStaticMeshes += 1;
	int32 EffectiveRes = LightingBake::GetEffectiveStaticLightMapResolution(Comp);
	bool bIsPowerOfTwo = EffectiveRes > 0 && ((EffectiveRes & (EffectiveRes - 1)) == 0);
	if (!bIsPowerOfTwo)
	{
		NonPowerOfTwoCount += 1;
	}

	FVector BoundsExtent = Comp.GetBoundsExtent();
	float ApproxSideMeters = FMath::Max(0.1f, (BoundsExtent.X + BoundsExtent.Y + BoundsExtent.Z) * 2.0f / 300.0f);
	float TexelsPerMeter = float(EffectiveRes) / ApproxSideMeters;

	if (TexelsPerMeter > MaxTexelsPerMeter || TexelsPerMeter < MinTexelsPerMeter)
	{
		bool bOver = TexelsPerMeter > MaxTexelsPerMeter;
		if (bOver)
		{
			OverAllocatedCount += 1;
		}
		else
		{
			StarvedCount += 1;
		}

		if (OutlierEntries.Num() < 50)
		{
			FJsonObject Entry;
			Entry.SetStringField("actor", MeshActor.GetActorNameOrLabel());
			Entry.SetStringField("mesh", Asset.GetName());
			Entry.SetNumberField("effectiveResolution", EffectiveRes);
			Entry.SetNumberField("texelsPerMeter", TexelsPerMeter);
			Entry.SetStringField("issue", bOver ? "OverAllocated" : "Starved");
			OutlierEntries.AddObject(Entry);
		}
	}
}

UE_LOGFMT(LogAngelscript, Log, "Audited {} static meshes: {} over-allocated, {} starved, {} non-POT.", AuditedStaticMeshes, OverAllocatedCount, StarvedCount, NonPowerOfTwoCount);

FJsonObject Report;
Report.SetNumberField("auditedStaticMeshes", AuditedStaticMeshes);
Report.SetNumberField("overAllocatedCount", OverAllocatedCount);
Report.SetNumberField("starvedCount", StarvedCount);
Report.SetNumberField("nonPowerOfTwoCount", NonPowerOfTwoCount);
Report.SetNumberField("minTexelsPerMeter", MinTexelsPerMeter);
Report.SetNumberField("maxTexelsPerMeter", MaxTexelsPerMeter);
Report.SetArrayField("outliers", OutlierEntries);

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
