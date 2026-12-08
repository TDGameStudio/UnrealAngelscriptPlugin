/**
 * @version v1
 * @summary Walk UObject outer chains on world actors and components to detect excessive outer depth or cross-world package ownership mismatches.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:SupportedNow
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:CoreUObject
 *
 * validate-outer-chain-package-depth
 */
/**
 * @begin validate-outer-chain-package-depth
 * @summary Traverses GetOuter() links from every actor and component, recording maximum chain depth and flagging outers outside the active world path.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for outer chain audit.");
}

FString WorldPath = World.GetPathName();
TArray<AActor> Actors;
GetAllActorsOfClass(Actors);

int32 MaxDepthObserved = 0;
int32 DeepChainCount = 0;
int32 ForeignOuterCount = 0;
FJsonArray Anomalies;

for (int32 ActorIdx = 0; ActorIdx < Actors.Num(); ++ActorIdx)
{
	AActor Current = Actors[ActorIdx];
	if (Current == nullptr)
	{
		continue;
	}

	int32 Depth = 0;
	bool bReachedActiveWorld = false;
	UObject Cursor = Current.GetOuter();
	while (Cursor != nullptr && Depth < 32)
	{
		Depth += 1;
		if (Cursor.GetPathName() == WorldPath)
		{
			bReachedActiveWorld = true;
		}
		Cursor = Cursor.GetOuter();
	}

	if (Depth > MaxDepthObserved)
	{
		MaxDepthObserved = Depth;
	}

	if (Depth >= 6 || !bReachedActiveWorld)
	{
		if (Depth >= 6)
		{
			DeepChainCount += 1;
		}
		if (!bReachedActiveWorld)
		{
			ForeignOuterCount += 1;
		}

		if (Anomalies.Num() < 32)
		{
			FJsonObject Item;
			Item.SetStringField("actor", Current.GetActorNameOrLabel());
			Item.SetStringField("class", Current.GetClass().GetName().ToString());
			Item.SetNumberField("outerDepth", Depth);
			Item.SetBoolField("reachedActiveWorld", bReachedActiveWorld);
			Item.SetStringField("path", Current.GetPathName());
			Anomalies.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName().ToString());
Report.SetStringField("worldPath", WorldPath);
Report.SetNumberField("scannedActors", Actors.Num());
Report.SetNumberField("maxOuterDepth", MaxDepthObserved);
Report.SetNumberField("deepChainCount", DeepChainCount);
Report.SetNumberField("foreignOuterCount", ForeignOuterCount);
Report.SetArrayField("anomalies", Anomalies);

UE_LOGFMT(LogAngelscript, Log, "Outer chain audit: max depth {}, {} deep chains, {} foreign outers across {} actors.", MaxDepthObserved, DeepChainCount, ForeignOuterCount, Actors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
