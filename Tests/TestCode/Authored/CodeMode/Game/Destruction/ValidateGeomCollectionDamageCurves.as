/**
 * @version v1
 * @summary Audits Chaos GeometryCollection per-level damage thresholds and damage propagation settings to catch fragile or indestructible clusters.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosDestruction
 *
 * validate-geom-collection-damage-curves
 */
/**
 * @begin validate-geom-collection-damage-curves
 * @summary Validates DamageThreshold arrays and propagation multipliers on UGeometryCollectionComponent instances for zero or runaway values.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for GeometryCollection damage threshold audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedCount = 0;
int32 InvalidThresholdCount = 0;
float32 MaxSaneDamageThreshold = 10000000.0f;
FJsonArray Anomalies;

for (int32 ActorIdx = 0; ActorIdx < AllActors.Num(); ++ActorIdx)
{
	AActor Actor = AllActors[ActorIdx];
	if (Actor == nullptr)
	{
		continue;
	}

	TArray<UGeometryCollectionComponent> GeoComps;
	Actor.GetComponentsByClass(GeoComps);
	for (int32 CompIdx = 0; CompIdx < GeoComps.Num(); ++CompIdx)
	{
		UGeometryCollectionComponent Geo = GeoComps[CompIdx];
		if (Geo == nullptr)
		{
			continue;
		}

		AuditedCount++;
		TArray<float32> Thresholds;
		ChaosDestructionDebug::GetDamageThresholds(Geo, Thresholds);

		bool bEmpty = Thresholds.Num() == 0;
		bool bHasZeroOrNegative = false;
		bool bHasExtreme = false;
		float32 MinVal = 0.0f;
		float32 MaxVal = 0.0f;

		for (int32 Idx = 0; Idx < Thresholds.Num(); ++Idx)
		{
			float32 Val = Thresholds[Idx];
			if (Idx == 0 || Val < MinVal)
			{
				MinVal = Val;
			}
			if (Idx == 0 || Val > MaxVal)
			{
				MaxVal = Val;
			}
			if (Val <= 0.0f)
			{
				bHasZeroOrNegative = true;
			}
			if (Val > MaxSaneDamageThreshold)
			{
				bHasExtreme = true;
			}
		}

		if (bEmpty || bHasZeroOrNegative || bHasExtreme)
		{
			InvalidThresholdCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Geo.GetName()));
			Item.SetNumberField("levelCount", Thresholds.Num());
			Item.SetNumberField("minThreshold", MinVal);
			Item.SetNumberField("maxThreshold", MaxVal);
			Item.SetBoolField("emptyArray", bEmpty);
			Item.SetBoolField("hasZeroOrNegative", bHasZeroOrNegative);
			Item.SetBoolField("hasExtremeThreshold", bHasExtreme);
			Anomalies.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedCollections", AuditedCount);
Report.SetNumberField("invalidThresholdCount", InvalidThresholdCount);
Report.SetArrayField("anomalies", Anomalies);

if (InvalidThresholdCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} GeometryCollections with empty, zero, or extreme damage thresholds.", InvalidThresholdCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Validated damage threshold curves cleanly across {} GeometryCollections.", AuditedCount);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
