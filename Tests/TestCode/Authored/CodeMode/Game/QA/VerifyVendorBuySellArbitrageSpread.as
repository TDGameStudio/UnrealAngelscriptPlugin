/**
 * @version v1
 * @summary Verify vendor buy and sell price spreads across live vendor actors to prevent infinite-currency buyback arbitrage exploits.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * verify-vendor-buy-sell-arbitrage-spread
 */
/**
 * @begin verify-vendor-buy-sell-arbitrage-spread
 * @summary Queries every live Vendor actor's catalog via EconomyDebug and flags any item whose sell-back price exceeds its purchase price or has negative cost.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for vendor arbitrage spread audit.");
}

TArray<AActor> Vendors;
GetAllActorsOfClassWithTag(FName("Vendor"), Vendors);

FJsonArray ArbitrageExploits;
int32 ListingsChecked = 0;

for (int32 Idx = 0; Idx < Vendors.Num(); ++Idx)
{
	AActor Vendor = Vendors[Idx];
	if (Vendor == nullptr)
	{
		continue;
	}

	TArray<FName> ItemIds;
	TArray<int32> BuyPrices;
	TArray<int32> SellPrices;
	EconomyDebug::GetVendorCatalogPricing(Vendor, ItemIds, BuyPrices, SellPrices);

	for (int32 LIdx = 0; LIdx < ItemIds.Num(); ++LIdx)
	{
		ListingsChecked += 1;
		int32 Buy = BuyPrices[LIdx];
		int32 Sell = SellPrices[LIdx];

		bool bInfiniteGoldLoop = Sell > Buy;
		bool bNegativePrice = Buy < 0 || Sell < 0;
		bool bFreeBuyWithPositiveSell = (Buy == 0 && Sell > 0);

		if (bInfiniteGoldLoop || bNegativePrice || bFreeBuyWithPositiveSell)
		{
			FJsonObject Item;
			Item.SetStringField("vendor", Vendor.GetActorNameOrLabel());
			Item.SetStringField("itemId", ItemIds[LIdx].ToString());
			Item.SetNumberField("buyPrice", Buy);
			Item.SetNumberField("sellPrice", Sell);
			Item.SetBoolField("arbitrageProfitLoop", bInfiniteGoldLoop);
			Item.SetBoolField("negativePrice", bNegativePrice);
			ArbitrageExploits.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("vendorsChecked", Vendors.Num());
Report.SetNumberField("listingsChecked", ListingsChecked);
Report.SetNumberField("exploitCount", ArbitrageExploits.Num());
Report.SetBoolField("passed", ArbitrageExploits.Num() == 0);
Report.SetArrayField("exploits", ArbitrageExploits);

UE_LOGFMT(LogAngelscript, Log, "Vendor arbitrage audit scanned {} listings across {} vendors ({} exploits).", ListingsChecked, Vendors.Num(), ArbitrageExploits.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
