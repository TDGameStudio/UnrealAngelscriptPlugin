/**
 * @version v1
 * @summary Audits UPhysicalMaterial friction, restitution, and density values on simulating bodies to catch bouncy or frictionless physics outliers.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * validate-chaos-phys-mat-friction
 */
/**
 * @begin validate-chaos-phys-mat-friction
 * @summary Inspects FBodyInstance::GetSimplePhysicalMaterial across simulating primitives to flag super-elastic restitution or near-zero friction.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for physical material audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedBodies = 0;
int32 HighRestitutionCount = 0;
int32 ZeroFrictionCount = 0;
FJsonArray Outliers;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UPrimitiveComponent> Primitives;
	Actor.GetComponentsByClass(Primitives);
	for (int32 CompIdx = 0; CompIdx < Primitives.Num(); ++CompIdx)
	{
		UPrimitiveComponent Prim = Primitives[CompIdx];
		if (Prim == nullptr || !Prim.IsSimulatingPhysics())
		{
			continue;
		}

		AuditedBodies++;
		UPhysicalMaterial PhysMat = Prim.GetBodyInstance().GetSimplePhysicalMaterial();
		if (PhysMat == nullptr)
		{
			continue;
		}

		bool bSuperBouncy = PhysMat.Restitution >= 0.95f;
		bool bZeroFriction = PhysMat.Friction <= 0.01f;

		if (bSuperBouncy)
		{
			HighRestitutionCount++;
		}
		if (bZeroFriction)
		{
			ZeroFrictionCount++;
		}

		if (bSuperBouncy || bZeroFriction)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("physicalMaterial", FString::Format("{}", PhysMat.GetName()));
			Item.SetNumberField("friction", PhysMat.Friction);
			Item.SetNumberField("restitution", PhysMat.Restitution);
			Item.SetNumberField("density", PhysMat.Density);
			Outliers.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedBodies", AuditedBodies);
Report.SetNumberField("highRestitutionCount", HighRestitutionCount);
Report.SetNumberField("zeroFrictionCount", ZeroFrictionCount);
Report.SetArrayField("outliers", Outliers);

UE_LOGFMT(LogAngelscript, Log, "PhysicalMaterial audit scanned {} bodies: {} high-restitution, {} near-zero friction.", AuditedBodies, HighRestitutionCount, ZeroFrictionCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
