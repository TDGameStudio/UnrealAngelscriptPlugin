/**
 * @version v1
 * @summary Detects simulating rigid bodies with extreme mass or inertia tensor outliers that destabilize Chaos constraint solving.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:PhysicsRuntime
 *
 * detect-physics-mass-and-inertia-outliers
 */
/**
 * @begin detect-physics-mass-and-inertia-outliers
 * @summary Measures mass and inertia tensor ranges across all simulating primitive components to flag near-zero masses and extreme heavy-to-light ratios.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for mass and inertia audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

float64 MinMass = 1000000000.0;
float64 MaxMass = 0.0;
int32 SimulatingCount = 0;
int32 OutlierCount = 0;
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

		SimulatingCount++;
		float64 Mass = Prim.GetMass();
		FVector Ext = Prim.GetBoundsExtent();
		FVector Inertia = FVector(Mass * (Ext.Y * Ext.Y + Ext.Z * Ext.Z) / 3.0, Mass * (Ext.X * Ext.X + Ext.Z * Ext.Z) / 3.0, Mass * (Ext.X * Ext.X + Ext.Y * Ext.Y) / 3.0);
		float64 MinInertia = FMath::Min(Inertia.X, FMath::Min(Inertia.Y, Inertia.Z));
		float64 MaxInertia = FMath::Max(Inertia.X, FMath::Max(Inertia.Y, Inertia.Z));

		if (Mass < MinMass)
		{
			MinMass = Mass;
		}
		if (Mass > MaxMass)
		{
			MaxMass = Mass;
		}

		bool bTooLight = Mass < 0.05;
		bool bTooHeavy = Mass > 50000.0;
		bool bAnisotropicInertia = MinInertia > 0.0 && (MaxInertia / MinInertia) > 500.0;

		if (bTooLight || bTooHeavy || bAnisotropicInertia)
		{
			OutlierCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
			Item.SetNumberField("massKg", Mass);
			Item.SetNumberField("minInertia", MinInertia);
			Item.SetNumberField("maxInertia", MaxInertia);
			Item.SetBoolField("tooLight", bTooLight);
			Item.SetBoolField("tooHeavy", bTooHeavy);
			Item.SetBoolField("anisotropicInertia", bAnisotropicInertia);
			Outliers.AddObject(Item);
		}
	}
}

float64 WorldMassRatio = (SimulatingCount > 0 && MinMass > 0.0001) ? (MaxMass / MinMass) : 0.0;

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("simulatingCount", SimulatingCount);
Report.SetNumberField("minMassKg", SimulatingCount > 0 ? MinMass : 0.0);
Report.SetNumberField("maxMassKg", MaxMass);
Report.SetNumberField("worldMassRatio", WorldMassRatio);
Report.SetNumberField("outlierCount", OutlierCount);
Report.SetArrayField("outliers", Outliers);

if (OutlierCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} mass or inertia outliers; world mass ratio is {}.", OutlierCount, WorldMassRatio);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Mass and inertia check passed across {} simulating bodies.", SimulatingCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
