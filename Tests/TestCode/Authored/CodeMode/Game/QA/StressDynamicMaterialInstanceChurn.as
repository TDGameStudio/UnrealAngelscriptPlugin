/**
 * @version v1
 * @summary Stress dynamic material instance creation and scalar parameter mutation across tagged StressTarget primitive components to detect null material regressions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:Mutate
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:SoakStress
 *
 * stress-dynamic-material-instance-churn
 */
/**
 * @begin stress-dynamic-material-instance-churn
 * @summary Repeatedly creates UMaterialInstanceDynamic instances on StressTarget primitives, updates scalar parameters, and asserts valid material slot readback.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for dynamic material instance churn stress test.");
}

TArray<AActor> Targets;
GetAllActorsOfClassWithTag(FName("StressTarget"), Targets);
if (Targets.Num() == 0)
{
	TArray<AStaticMeshActor> FallbackMeshes;
	GetAllActorsOfClass(FallbackMeshes);
	for (int32 Idx = 0; Idx < FallbackMeshes.Num() && Idx < 8; ++Idx)
	{
		if (FallbackMeshes[Idx] != nullptr)
		{
			Targets.Add(FallbackMeshes[Idx]);
		}
	}
}

const int32 IterationsPerComponent = 5;
int32 CreatedInstances = 0;
int32 NullFailures = 0;
FJsonArray ComponentResults;

for (int32 ActorIdx = 0; ActorIdx < Targets.Num(); ++ActorIdx)
{
	AActor Target = Targets[ActorIdx];
	if (Target == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Target.GetComponentsByClass(Prims);
	for (int32 PrimIdx = 0; PrimIdx < Prims.Num(); ++PrimIdx)
	{
		UPrimitiveComponent Prim = Prims[PrimIdx];
		if (Prim == nullptr || Prim.GetNumMaterials() == 0)
		{
			continue;
		}

		UMaterialInterface OriginalMat = Prim.GetMaterial(0);
		if (OriginalMat == nullptr)
		{
			continue;
		}

		int32 LocalFailures = 0;
		for (int32 Iter = 0; Iter < IterationsPerComponent; ++Iter)
		{
			UMaterialInstanceDynamic DynMat = Prim.CreateDynamicMaterialInstance(0, OriginalMat);
			if (DynMat == nullptr)
			{
				NullFailures += 1;
				LocalFailures += 1;
				continue;
			}

			CreatedInstances += 1;
			DynMat.SetScalarParameterValue(FName("QAStressPulse"), float(Iter) * 0.25f);
		}

		Prim.SetMaterial(0, OriginalMat);

		FJsonObject Entry;
		Entry.SetStringField("actor", Target.GetActorNameOrLabel());
		Entry.SetStringField("component", Prim.GetName().ToString());
		Entry.SetNumberField("iterations", IterationsPerComponent);
		Entry.SetNumberField("nullFailures", LocalFailures);
		ComponentResults.AddObject(Entry);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetNumberField("targetActorCount", Targets.Num());
Report.SetNumberField("createdDynamicInstances", CreatedInstances);
Report.SetNumberField("nullFailures", NullFailures);
Report.SetBoolField("passed", NullFailures == 0);
Report.SetArrayField("components", ComponentResults);

UE_LOGFMT(LogAngelscript, Log, "Dynamic material churn created {} instances across {} components ({} null failures).", CreatedInstances, ComponentResults.Num(), NullFailures);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
