/**
 * @summary Verify player wallet currency balances against negative underflow, signed 32-bit overflow danger zones, and per-currency hard caps.
 * @topic CodeMode, GameTest, Game, QA, CodeModeGame, Status:PendingBind, Fixture:RuntimeGameWorld, Access:ReadOnly, ExpectedOutcome:ExecPassed, Cap:ClangAutoBind, Cap:RuntimeDeepDebug
 */

/**
 * @begin verify-currency-overflow-and-underflow-guards
 * @summary Audits every player's multi-currency wallet via EconomyDebug to detect negative balances, overflow risk near INT32_MAX, or cap breaches.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for currency overflow and underflow audit.");
}

TArray<APlayerState> PlayerStates;
GetAllActorsOfClass(PlayerStates);

const int64 OverflowDangerThreshold = 2000000000;
FJsonArray Violations;
int32 WalletsChecked = 0;

for (int32 Idx = 0; Idx < PlayerStates.Num(); ++Idx)
{
	APlayerState PS = PlayerStates[Idx];
	if (PS == nullptr)
	{
		continue;
	}

	WalletsChecked += 1;
	TArray<FName> CurrencyIds;
	TArray<int64> Balances;
	TArray<int64> HardCaps;
	EconomyDebug::GetPlayerWalletBalances(PS, CurrencyIds, Balances, HardCaps);

	for (int32 CIdx = 0; CIdx < CurrencyIds.Num(); ++CIdx)
	{
		int64 Balance = Balances[CIdx];
		int64 Cap = HardCaps[CIdx];

		bool bUnderflow = Balance < 0;
		bool bExceedsCap = Cap > 0 && Balance > Cap;
		bool bNearInt32Overflow = Balance >= OverflowDangerThreshold;

		if (bUnderflow || bExceedsCap || bNearInt32Overflow)
		{
			FJsonObject Item;
			Item.SetStringField("player", PS.GetPlayerName());
			Item.SetStringField("currency", CurrencyIds[CIdx].ToString());
			Item.SetNumberField("balance", double(Balance));
			Item.SetNumberField("hardCap", double(Cap));
			Item.SetBoolField("underflow", bUnderflow);
			Item.SetBoolField("exceedsCap", bExceedsCap);
			Item.SetBoolField("nearInt32Overflow", bNearInt32Overflow);
			Violations.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("walletsChecked", WalletsChecked);
Report.SetNumberField("violationCount", Violations.Num());
Report.SetBoolField("passed", Violations.Num() == 0);
Report.SetArrayField("violations", Violations);

UE_LOGFMT(LogAngelscript, Log, "Currency guard audit checked {} player wallets ({} overflow/underflow violations).", WalletsChecked, Violations.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
