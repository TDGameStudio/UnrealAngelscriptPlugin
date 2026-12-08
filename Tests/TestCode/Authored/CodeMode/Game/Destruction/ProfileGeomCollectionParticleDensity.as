/**
 * @version v1
 * @summary Audits Chaos GeometryCollection implicit collision sample density and particle-implicit budgets to prevent contact-manifold explosions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosDestruction
 *
 * profile-geom-collection-particle-density
 */
/**
 * @begin profile-geom-collection-particle-density
 * @summary Inspects per-piece collision sample counts and implicit shape types on UGeometryCollectionComponent proxies to flag heavy contact generators.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for GeometryCollection collision particle density audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedCount = 0;
int32 DenseCount = 0;
int32 MaxSamplesPerCollection = 4096;
int32 TotalCollisionSamples = 0;
FJsonArray DenseCollections;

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
		FChaosCollisionParticleStats CollStats = ChaosDestructionDebug::GetCollisionParticleStats(Geo);
		TotalCollisionSamples += CollStats.TotalCollisionParticles;

		if (CollStats.TotalCollisionParticles > MaxSamplesPerCollection)
		{
			DenseCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Geo.GetName()));
			Item.SetNumberField("totalCollisionParticles", CollStats.TotalCollisionParticles);
			Item.SetNumberField("maxParticlesPerPiece", CollStats.MaxParticlesPerPiece);
			Item.SetStringField("implicitType", CollStats.ImplicitTypeName);
			DenseCollections.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedCollections", AuditedCount);
Report.SetNumberField("totalCollisionSamples", TotalCollisionSamples);
Report.SetNumberField("denseCollectionCount", DenseCount);
Report.SetArrayField("denseCollections", DenseCollections);

if (DenseCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} GeometryCollections exceeding {} collision samples (world total {}).", DenseCount, MaxSamplesPerCollection, TotalCollisionSamples);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Audited {} GeometryCollections with {} total collision samples.", AuditedCount, TotalCollisionSamples);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
