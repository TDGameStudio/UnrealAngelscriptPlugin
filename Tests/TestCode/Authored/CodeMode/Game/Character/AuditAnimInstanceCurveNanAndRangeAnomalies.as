/**
 * @version v1
 * @summary Audit runtime UAnimInstance animation curve values for NaN, infinite, or extreme out-of-range weights across skeletal meshes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:AnimRuntime
 *
 * audit-anim-instance-curve-nan-and-range-anomalies
 */
/**
 * @begin audit-anim-instance-curve-nan-and-range-anomalies
 * @summary Queries active animation curves on every live USkeletalMeshComponent's UAnimInstance and flags non-finite or runaway curve magnitudes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for animation curve audit.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

FJsonArray Violations;
int32 AnimInstanceCount = 0;
int32 TotalCurvesChecked = 0;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Owner = Actors[ActorIdx];
	if (Owner == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> SkelComps;
	Owner.GetComponentsByClass(SkelComps);

	for (int32 CompIdx = 0; CompIdx < SkelComps.Num(); ++CompIdx)
	{
		USkeletalMeshComponent Skel = SkelComps[CompIdx];
		if (Skel == nullptr)
		{
			continue;
		}

		UAnimInstance AnimInst = Skel.GetAnimInstance();
		if (AnimInst == nullptr)
		{
			continue;
		}

		AnimInstanceCount += 1;
		TArray<FName> CurveNames;
		AnimInst.GetActiveCurveNames(EAnimCurveType::AttributeCurve, CurveNames);

		for (int32 CurveIdx = 0; CurveIdx < CurveNames.Num(); ++CurveIdx)
		{
			FName CurveName = CurveNames[CurveIdx];
			float64 Val = AnimInst.GetCurveValue(CurveName);
			TotalCurvesChecked += 1;

			if (!Math::IsFinite(Val) || Math::Abs(Val) > 100.0)
			{
				FJsonObject Item;
				Item.SetStringField("actor", Owner.GetActorNameOrLabel());
				Item.SetStringField("component", Skel.GetName());
				Item.SetStringField("curveName", f"{CurveName}");
				Item.SetBoolField("isFinite", Math::IsFinite(Val));
				Item.SetNumberField("value", Math::IsFinite(Val) ? Val : 0.0);
				Violations.AddObject(Item);
				Warning(f"Anomalous anim curve '{CurveName}' on {Owner.GetActorNameOrLabel()}.");
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("animInstanceCount", AnimInstanceCount);
Report.SetNumberField("totalCurvesChecked", TotalCurvesChecked);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetArrayField("violations", Violations);

Log(f"Anim curve audit inspected {TotalCurvesChecked} active curves across {AnimInstanceCount} anim instances ({Violations.Num()} anomalies).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
