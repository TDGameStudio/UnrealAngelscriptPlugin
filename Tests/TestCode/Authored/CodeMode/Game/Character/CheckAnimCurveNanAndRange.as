/**
 * @version v1
 * @summary Audit runtime UAnimInstance animation curve values for NaN, infinite, or extreme out-of-range weights across skeletal meshes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:AnimRuntime
 *
 * check-anim-curve-nan-and-range
 */
/**
 * @begin check-anim-curve-nan-and-range
 * @summary Queries active animation curves on every live USkeletalMeshComponent's UAnimInstance and flags non-finite or runaway curve magnitudes.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for anim curve NaN/range check.");
}

TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

TArray<FName> ProbeCurves;
ProbeCurves.Add(FName("Speed"));
ProbeCurves.Add(FName("Weight"));
ProbeCurves.Add(FName("Mask_AimOffset"));
ProbeCurves.Add(FName("DistanceCurve"));

int32 ScannedInstances = 0;
FJsonArray Findings;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Actor = Actors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<USkeletalMeshComponent> Meshes;
	Actor.GetComponentsByClass(Meshes);
	for (int32 MeshIdx = 0; MeshIdx < Meshes.Num(); ++MeshIdx)
	{
		USkeletalMeshComponent Skel = Meshes[MeshIdx];
		if (Skel == nullptr)
		{
			continue;
		}

		const TArray<UAnimInstance>& Linked = Skel.GetLinkedAnimInstances();
		for (int32 AnimIdx = 0; AnimIdx < Linked.Num(); ++AnimIdx)
		{
			UAnimInstance Anim = Linked[AnimIdx];
			if (Anim == nullptr)
			{
				continue;
			}

			ScannedInstances += 1;
			for (int32 CurveIdx = 0; CurveIdx < ProbeCurves.Num(); ++CurveIdx)
			{
				float32 Val = 0.0f;
				bool bFound = Anim.GetCurveValueWithDefault(ProbeCurves[CurveIdx], 0.0f, Val);
				if (bFound && (FMath::IsNaN(Val) || FMath::Abs(Val) > 10000.0f))
				{
					FJsonObject Item;
					Item.SetStringField("actor", Actor.GetActorNameOrLabel());
					Item.SetStringField("curve", FString::Format("{}", ProbeCurves[CurveIdx]));
					Item.SetNumberField("value", Val);
					Findings.AddObject(Item);
				}
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("scannedAnimInstances", ScannedInstances);
Report.SetNumberField("findingCount", Findings.Num());
Report.SetArrayField("findings", Findings);

UE_LOGFMT(LogAngelscript, Log, "Anim curve check scanned {} linked AnimInstances and found {} anomalies.", ScannedInstances, Findings.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
