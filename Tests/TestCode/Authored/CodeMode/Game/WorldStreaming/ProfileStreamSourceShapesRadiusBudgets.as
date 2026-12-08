/**
 * @version v1
 * @summary Audits custom FStreamingSourceShape radii and sector angles on runtime UWorldPartitionStreamingSourceComponent instances against cell memory budgets.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:WorldPartitionStreaming
 *
 * profile-stream-source-shapes-radius-budgets
 */
/**
 * @begin profile-stream-source-shapes-radius-budgets
 * @summary Inspects FStreamingSourceShape arrays via WorldPartitionRuntimeDebug to flag oversized radii or invalid zero-angle streaming sectors.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active runtime world available for streaming source shape audit.");
}

const float32 MaxAllowedShapeRadiusCm = 50000.0f;
TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 AuditedComponents = 0;
int32 TotalShapes = 0;
int32 OverBudgetShapes = 0;
FJsonArray Violations;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UWorldPartitionStreamingSourceComponent> Comps;
	Actor.GetComponentsByClass(Comps);
	for (int32 CompIdx = 0; CompIdx < Comps.Num(); ++CompIdx)
	{
		UWorldPartitionStreamingSourceComponent Comp = Comps[CompIdx];
		if (Comp == nullptr || !Comp.IsStreamingEnabled())
		{
			continue;
		}

		AuditedComponents += 1;
		TArray<float32> ShapeRadii;
		TArray<float32> SectorAngles;
		TArray<bool> UseGridRanges;
		WorldPartitionRuntimeDebug::GetStreamingSourceShapes(Comp, ShapeRadii, SectorAngles, UseGridRanges);

		for (int32 ShapeIdx = 0; ShapeIdx < ShapeRadii.Num(); ++ShapeIdx)
		{
			TotalShapes += 1;
			float32 Radius = ShapeRadii[ShapeIdx];
			float32 Angle = SectorAngles[ShapeIdx];
			bool bUseGrid = UseGridRanges[ShapeIdx];

			if ((!bUseGrid && Radius > MaxAllowedShapeRadiusCm) || (!bUseGrid && Radius <= 0.0f) || Angle < 0.0f || Angle > 360.0f)
			{
				OverBudgetShapes += 1;
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("component", FString::Format("{}", Comp.GetName()));
				Item.SetNumberField("shapeIndex", ShapeIdx);
				Item.SetNumberField("radiusCm", Radius);
				Item.SetNumberField("sectorAngleDeg", Angle);
				Item.SetBoolField("useGridLoadingRange", bUseGrid);
				Violations.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetNumberField("auditedComponents", AuditedComponents);
Report.SetNumberField("totalShapes", TotalShapes);
Report.SetNumberField("maxAllowedRadiusCm", MaxAllowedShapeRadiusCm);
Report.SetNumberField("overBudgetShapes", OverBudgetShapes);
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Streaming source shape audit: {} of {} shapes across {} components violated radius or angle budgets.", OverBudgetShapes, TotalShapes, AuditedComponents);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
