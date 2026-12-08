/**
 * @version v1
 * @summary Check runtime crafting recipes for self-referential dependency cycles, zero output yields, or negative ingredient requirements.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-crafting-recipe-cycle-and-negative-cost
 */
/**
 * @begin check-crafting-recipe-cycle-and-negative-cost
 * @summary Audits registered crafting recipes via EconomyDebug using flat edge arrays to detect negative input costs, zero outputs, or direct conversion loops.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for crafting recipe integrity audit.");
}

TArray<FName> RecipeIds;
TArray<FName> OutputItemIds;
TArray<int32> OutputCounts;
EconomyDebug::GetAllCraftingRecipes(World, RecipeIds, OutputItemIds, OutputCounts);

FJsonArray InvalidRecipes;
TMap<FName, FName> PrimaryInputByOutput;

for (int32 Idx = 0; Idx < RecipeIds.Num(); ++Idx)
{
	FName RecipeId = RecipeIds[Idx];
	FName OutItem = OutputItemIds[Idx];
	int32 OutCount = OutputCounts[Idx];

	TArray<FName> IngredientIds;
	TArray<int32> IngredientCounts;
	EconomyDebug::GetRecipeIngredients(World, RecipeId, IngredientIds, IngredientCounts);

	bool bZeroOutput = OutCount <= 0 || OutItem == NAME_None;
	bool bInvalidIngredient = IngredientIds.Num() == 0;
	bool bSelfCycle = false;

	for (int32 IIdx = 0; IIdx < IngredientIds.Num(); ++IIdx)
	{
		if (IngredientCounts[IIdx] <= 0 || IngredientIds[IIdx] == NAME_None)
		{
			bInvalidIngredient = true;
		}
		if (IngredientIds[IIdx] == OutItem)
		{
			bSelfCycle = true;
		}
	}

	if (IngredientIds.Num() == 1 && OutItem != NAME_None)
	{
		FName ReverseTarget;
		if (PrimaryInputByOutput.Find(IngredientIds[0], ReverseTarget) && ReverseTarget == OutItem)
		{
			bSelfCycle = true;
		}
		PrimaryInputByOutput.Add(OutItem, IngredientIds[0]);
	}

	if (bZeroOutput || bInvalidIngredient || bSelfCycle)
	{
		FJsonObject Item;
		Item.SetStringField("recipeId", RecipeId.ToString());
		Item.SetStringField("outputItem", OutItem.ToString());
		Item.SetNumberField("outputCount", OutCount);
		Item.SetBoolField("zeroOutput", bZeroOutput);
		Item.SetBoolField("invalidIngredient", bInvalidIngredient);
		Item.SetBoolField("craftingCycleDetected", bSelfCycle);
		InvalidRecipes.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("recipesChecked", RecipeIds.Num());
Report.SetNumberField("invalidRecipeCount", InvalidRecipes.Num());
Report.SetBoolField("passed", InvalidRecipes.Num() == 0);
Report.SetArrayField("invalidRecipes", InvalidRecipes);

UE_LOGFMT(LogAngelscript, Log, "Crafting recipe audit verified {} recipes ({} invalid or cyclic).", RecipeIds.Num(), InvalidRecipes.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
