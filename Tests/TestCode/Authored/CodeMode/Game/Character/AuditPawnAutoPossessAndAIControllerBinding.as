/**
 * @version v1
 * @summary Audit APawn AutoPossessPlayer, AutoPossessAI, and AIControllerClass settings to detect conflicting possession rules or null AI controller classes.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Cap:GameplayFramework
 *
 * audit-pawn-auto-possess-and-ai-controller-binding
 */
/**
 * @begin audit-pawn-auto-possess-and-ai-controller-binding
 * @summary Inspects AutoPossessPlayer, AutoPossessAI, and AIControllerClass on all pawns to catch missing AI controller classes or dual auto-possess conflicts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for pawn auto-possess audit.");
}

TArray<APawn> Pawns;
GetAllActorsOfClass(Pawns);

FJsonArray Issues;
int32 AiConfiguredCount = 0;
int32 PlayerConfiguredCount = 0;

for (int32 Index = 0; Index < Pawns.Num(); ++Index)
{
	APawn Pawn = Pawns[Index];
	if (Pawn == nullptr)
	{
		continue;
	}

	bool bAutoPlayer = Pawn.AutoPossessPlayer != EAutoReceiveInput::Disabled;
	bool bAutoAI = Pawn.AutoPossessAI != EAutoPossessAI::Disabled;
	UClass AiClass = Pawn.AIControllerClass;

	if (bAutoPlayer)
	{
		PlayerConfiguredCount += 1;
	}
	if (bAutoAI)
	{
		AiConfiguredCount += 1;
	}

	if (bAutoPlayer && bAutoAI)
	{
		FJsonObject Item;
		Item.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Item.SetStringField("issue", "BothAutoPossessPlayerAndAutoPossessAIEnabled");
		Issues.AddObject(Item);
	}

	if (bAutoAI && AiClass == nullptr)
	{
		FJsonObject Item;
		Item.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Item.SetStringField("issue", "AutoPossessAIEnabledWithNullAIControllerClass");
		Issues.AddObject(Item);
	}

	if (bAutoAI && Pawn.GetController() == nullptr && !Pawn.IsHidden())
	{
		FJsonObject Item;
		Item.SetStringField("pawn", Pawn.GetActorNameOrLabel());
		Item.SetStringField("aiControllerClass", AiClass != nullptr ? AiClass.GetName() : "None");
		Item.SetStringField("issue", "AutoPossessAIPawnRemainsUnpossessed");
		Issues.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("pawnCount", Pawns.Num());
Report.SetNumberField("playerAutoPossessCount", PlayerConfiguredCount);
Report.SetNumberField("aiAutoPossessCount", AiConfiguredCount);
Report.SetNumberField("issueCount", Issues.Num());
Report.SetArrayField("issues", Issues);

Log(f"Pawn auto-possess audit inspected {Pawns.Num()} pawns ({Issues.Num()} configuration issues).");
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
