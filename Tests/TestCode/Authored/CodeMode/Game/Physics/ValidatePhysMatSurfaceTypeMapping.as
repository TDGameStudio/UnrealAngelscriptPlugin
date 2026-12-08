/**
 * @version v1
 * @summary Audits runtime world primitives for assigned PhysicalMaterials and EPhysicalSurface types to detect unmapped default walkable surfaces.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:PhysicalSurface
 *
 * validate-phys-mat-surface-type-mapping
 */
/**
 * @begin validate-phys-mat-surface-type-mapping
 * @summary Builds a histogram of resolved EPhysicalSurface types across colliding UPrimitiveComponent instances and flags SurfaceType_Default gaps.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for PhysicalMaterial surface-type coverage audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

TMap<FString, int32> SurfaceHistogram;
int32 AuditedPrimitives = 0;
int32 DefaultSurfaceCount = 0;
FJsonArray UnmappedSamples;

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
		if (Prim == nullptr || Prim.GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			continue;
		}

		AuditedPrimitives++;
		FPhysicalSurfaceAuditInfo Surf = PhysicalSurfaceDebug::ResolvePrimarySurfaceInfo(Prim);
		int32 PrevCount = 0;
		SurfaceHistogram.Find(Surf.SurfaceTypeName, PrevCount);
		SurfaceHistogram.Add(Surf.SurfaceTypeName, PrevCount + 1);

		if (Surf.bIsDefaultSurface)
		{
			DefaultSurfaceCount++;
			if (UnmappedSamples.Num() < 50)
			{
				FJsonObject Item;
				Item.SetStringField("actor", Actor.GetActorNameOrLabel());
				Item.SetStringField("component", FString::Format("{}", Prim.GetName()));
				Item.SetStringField("physMatName", Surf.PhysMaterialName);
				UnmappedSamples.AddObject(Item);
			}
		}
	}
}

FJsonObject HistogramJson;
for (auto& __Pair : SurfaceHistogram)
{
	auto SurfaceKey = __Pair.Key;
	auto SurfaceCount = __Pair.Value;
	HistogramJson.SetNumberField(SurfaceKey, SurfaceCount);
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("auditedPrimitives", AuditedPrimitives);
Report.SetNumberField("defaultSurfaceCount", DefaultSurfaceCount);
Report.SetObjectField("surfaceHistogram", HistogramJson);
Report.SetArrayField("unmappedSamples", UnmappedSamples);

if (DefaultSurfaceCount > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Found {} of {} colliding primitives resolving to SurfaceType_Default.", DefaultSurfaceCount, AuditedPrimitives);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "All {} colliding primitives resolve to explicit EPhysicalSurface types.", AuditedPrimitives);
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
