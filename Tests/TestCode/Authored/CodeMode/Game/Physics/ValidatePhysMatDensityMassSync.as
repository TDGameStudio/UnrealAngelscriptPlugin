/**
 * @version v1
 * @summary Audits PhysicalMaterial density and destruction damage-modifier parameters across destructible and buoyant primitives for realism outliers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PhysicalSurface
 *
 * validate-phys-mat-density-mass-sync
 */
/**
 * @begin validate-phys-mat-density-mass-sync
 * @summary Inspects UPhysicalMaterial density, raise-mass-to-power, and destructible damage threshold scale on simulating world primitives.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for PhysicalMaterial density and destruction mass audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedPrimitives = 0;
int32 OutlierCount = 0;
FJsonArray Outliers;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Prims;
	Actor.GetComponentsByClass(Prims);
	for (int32 CompIdx = 0; CompIdx < Prims.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Prims[CompIdx];
		if (Prim == nullptr || !Prim.IsSimulatingPhysics())
		{
			continue;
		}

		AuditedPrimitives++;
		FPhysicalMaterialMassProfile MassProf = PhysicalSurfaceDebug::GetPhysicalMaterialMassProfile(Prim);
		bool bInvalidDensity = MassProf.Density <= 0.05f || MassProf.Density > 25.0f;
		bool bExtremeMassScale = MassProf.ComputedMassKg <= 0.01f || MassProf.ComputedMassKg > 500000.0f;
		bool bZeroDamageMod = MassProf.DestructibleDamageThresholdScale <= 0.0f;

		if (bInvalidDensity || bExtremeMassScale || bZeroDamageMod)
		{
			OutlierCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Item.SetStringField("physMaterial", MassProf.PhysMaterialName);
			Item.SetNumberField("density", MassProf.Density);
			Item.SetNumberField("computedMassKg", MassProf.ComputedMassKg);
			Item.SetNumberField("damageThresholdScale", MassProf.DestructibleDamageThresholdScale);
			Outliers.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedSimulatingPrimitives", AuditedPrimitives);
Report.SetNumberField("outlierCount", OutlierCount);
Report.SetArrayField("outliers", Outliers);

if (OutlierCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} simulating primitives with extreme PhysicalMaterial density, mass, or zero damage threshold scale.", OutlierCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Validated PhysicalMaterial density and mass profiles across {} simulating primitives.", AuditedPrimitives);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
