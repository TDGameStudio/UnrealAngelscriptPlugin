/**
 * @version v1
 * @summary Detect large visible world primitives missing Lumen Mesh Cards or Distance Field coverage that cause GI leaking.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-lumen-card-coverage-and-mesh-sdf-gaps
 */
/**
 * @begin detect-lumen-card-coverage-and-mesh-sdf-gaps
 * @summary Queries LumenDebug primitive coverage records to flag large architectural meshes excluded from Lumen Scene cards or Mesh SDFs.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for Lumen card coverage audit.");
}

auto CoverageList = LumenDebug::GetPrimitiveCardCoverage(World);
int32 MissingCardsCount = 0;
int32 MissingSdfCount = 0;
int32 NonUniformScaleCount = 0;
FJsonArray GapSamples;

for (int32 Idx = 0; Idx < CoverageList.Num(); ++Idx)
{
	auto Entry = CoverageList[Idx];
	if (Entry.BoundsRadiusCm < 150.0f)
	{
		continue;
	}

	bool bNoCards = Entry.CardCount == 0;
	bool bNoSdf = !Entry.bHasValidMeshSdf;
	bool bSkewed = Entry.MaxScaleRatio > 4.0f;

	if (bNoCards)
	{
		MissingCardsCount += 1;
	}
	if (bNoSdf)
	{
		MissingSdfCount += 1;
	}
	if (bSkewed)
	{
		NonUniformScaleCount += 1;
	}

	if ((bNoCards || bNoSdf || bSkewed) && GapSamples.Num() < 30)
	{
		FJsonObject Item;
		Item.SetStringField("actorName", Entry.ActorName);
		Item.SetStringField("meshPath", Entry.MeshAssetPath);
		Item.SetNumberField("boundsRadiusCm", Entry.BoundsRadiusCm);
		Item.SetNumberField("cardCount", Entry.CardCount);
		Item.SetBoolField("hasValidMeshSdf", Entry.bHasValidMeshSdf);
		Item.SetNumberField("maxScaleRatio", Entry.MaxScaleRatio);
		GapSamples.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("evaluatedPrimitives", CoverageList.Num());
Report.SetNumberField("missingCardsCount", MissingCardsCount);
Report.SetNumberField("missingMeshSdfCount", MissingSdfCount);
Report.SetNumberField("extremeNonUniformScaleCount", NonUniformScaleCount);
Report.SetArrayField("coverageGapSamples", GapSamples);

UE_LOGFMT(LogAngelscript, Log, "Lumen coverage audit: {} missing cards, {} missing SDFs, {} extreme scale ratios.", MissingCardsCount, MissingSdfCount, NonUniformScaleCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
