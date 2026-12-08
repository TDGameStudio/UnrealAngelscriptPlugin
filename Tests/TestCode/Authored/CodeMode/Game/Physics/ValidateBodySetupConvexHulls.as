/**
 * @version v1
 * @summary Inspects UBodySetup::AggGeom convex hull vertex counts and bounding volumes to catch degenerate hulls that destabilize GJK narrowphase.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:ChaosPhysics
 *
 * validate-body-setup-convex-hulls
 */
/**
 * @begin validate-body-setup-convex-hulls
 * @summary Walks UBodySetup::AggGeom.ConvexElems across active components to flag near-zero volume hulls or hulls exceeding 64 vertices.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld is available for convex hull geometry audit.");
}

TArray<AActor> AllActors;
GetAllActorsOfClass(AActor::StaticClass(), AllActors);

TMap<FString, bool> VisitedAssets;
int32 TotalHullsChecked = 0;
int32 DegenerateHullCount = 0;
int32 HighVertexHullCount = 0;
FJsonArray Offenders;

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
		if (Prim == nullptr)
		{
			continue;
		}

		UBodySetup Setup = Prim.GetBodySetup();
		if (Setup == nullptr)
		{
			continue;
		}

		FString AssetKey = Setup.GetOuter() != nullptr ? Setup.GetOuter().GetPathName() : Setup.GetPathName();
		if (VisitedAssets.Contains(AssetKey))
		{
			continue;
		}
		VisitedAssets.Add(AssetKey, true);

		for (int32 HullIdx = 0; HullIdx < Setup.AggGeom.ConvexElems.Num(); ++HullIdx)
		{
			FKConvexElem Hull = Setup.AggGeom.ConvexElems[HullIdx];
			TotalHullsChecked++;
			int32 VertexCount = Hull.VertexData.Num();
			FVector Size = Hull.ElemBox.GetSize();
			float64 BoxVolume = Size.X * Size.Y * Size.Z;

			bool bDegenerate = VertexCount < 4 || BoxVolume < 1.0;
			bool bHighVertex = VertexCount > 64;

			if (bDegenerate)
			{
				DegenerateHullCount++;
			}
			if (bHighVertex)
			{
				HighVertexHullCount++;
			}

			if (bDegenerate || bHighVertex)
			{
				FJsonObject Item;
				Item.SetStringField("assetPath", AssetKey);
				Item.SetNumberField("hullIndex", HullIdx);
				Item.SetNumberField("vertexCount", VertexCount);
				Item.SetNumberField("boxVolumeCm3", BoxVolume);
				Item.SetBoolField("degenerate", bDegenerate);
				Item.SetBoolField("highVertexCount", bHighVertex);
				Offenders.AddObject(Item);
			}
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", FString::Format("{}", World.GetName()));
Report.SetNumberField("totalHullsChecked", TotalHullsChecked);
Report.SetNumberField("degenerateHullCount", DegenerateHullCount);
Report.SetNumberField("highVertexHullCount", HighVertexHullCount);
Report.SetArrayField("offenders", Offenders);

UE_LOGFMT(LogAngelscript, Log, "Convex hull audit inspected {} hulls: {} degenerate, {} over 64 vertices.", TotalHullsChecked, DegenerateHullCount, HighVertexHullCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
