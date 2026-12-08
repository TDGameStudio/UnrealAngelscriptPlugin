/**
 * @version v1
 * @summary Audits GeometryCollection anchor field coverage to ensure anchored destructible buildings overlap at least one valid initialization field.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosDestruction
 *
 * check-geom-collection-anchor-coverage
 */
/**
 * @begin check-geom-collection-anchor-coverage
 * @summary Checks InitializationFields references and world-space bounds intersection on UGeometryCollectionComponent actors to catch unanchored structures.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for GeometryCollection anchor field coverage audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

int32 AuditedWithAnchors = 0;
int32 UncoveredAnchorCount = 0;
FJsonArray UncoveredList;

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

		FChaosAnchorCoverageResult Coverage = ChaosDestructionDebug::ValidateInitializationFields(Geo);
		if (Coverage.ConfiguredFieldCount <= 0)
		{
			continue;
		}

		AuditedWithAnchors++;
		if (Coverage.NullFieldCount > 0 || Coverage.AnchoredParticleCount == 0)
		{
			UncoveredAnchorCount++;
			FJsonObject Item;
			Item.SetStringField("actor", Actor.GetActorNameOrLabel());
			Item.SetStringField("component", FString::Format("{}", Geo.GetName()));
			Item.SetNumberField("configuredFields", Coverage.ConfiguredFieldCount);
			Item.SetNumberField("nullFields", Coverage.NullFieldCount);
			Item.SetNumberField("anchoredParticles", Coverage.AnchoredParticleCount);
			UncoveredList.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("collectionsWithInitFields", AuditedWithAnchors);
Report.SetNumberField("uncoveredAnchorCount", UncoveredAnchorCount);
Report.SetArrayField("uncoveredCollections", UncoveredList);

if (UncoveredAnchorCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} GeometryCollections with null initialization fields or zero anchored particles.", UncoveredAnchorCount);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "Verified anchor field coverage on {} GeometryCollections.", AuditedWithAnchors);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
