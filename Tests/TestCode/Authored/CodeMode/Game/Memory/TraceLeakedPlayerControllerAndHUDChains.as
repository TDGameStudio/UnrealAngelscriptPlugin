/**
 * @version v1
 * @summary Trace GC root chains for orphaned APlayerController and AHUD instances belonging to inactive or torn-down worlds.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * trace-leaked-player-controller-and-hud-chains
 */
/**
 * @begin trace-leaked-player-controller-and-hud-chains
 * @summary Scans GUObjectArray for APlayerController and AHUD objects outside the active world and extracts their shortest GC root chains.
 * @topic CodeMode
 */
UWorld CurrentWorld = GetCurrentWorld();
FString CurrentWorldPath = CurrentWorld != nullptr ? CurrentWorld.GetPathName() : "";

int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
int32 LeakedPCs = 0;
int32 LeakedHUDs = 0;
FJsonArray LeakedEntries;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || GUObjectArray::IsUnreachable(Idx))
	{
		continue;
	}

	if (Obj.HasAnyFlags(EObjectFlags::RF_ClassDefaultObject))
	{
		continue;
	}

	APlayerController PC = Cast<APlayerController>(Obj);
	AHUD HudObj = Cast<AHUD>(Obj);
	if (PC == nullptr && HudObj == nullptr)
	{
		continue;
	}

	AActor TargetActor = PC != nullptr ? Cast<AActor>(PC) : Cast<AActor>(HudObj);
	UWorld OwnerWorld = TargetActor.GetWorld();
	FString OwnerWorldPath = OwnerWorld != nullptr ? OwnerWorld.GetPathName() : "None";

	if (OwnerWorldPath != CurrentWorldPath)
	{
		if (PC != nullptr)
		{
			LeakedPCs += 1;
		}
		else
		{
			LeakedHUDs += 1;
		}

		TArray<FString> Chains;
		GCDebug::FindReferenceChains(TargetActor, EReferenceChainSearchMode::Shortest, Chains);

		FJsonArray ChainArr;
		for (int32 c = 0; c < Chains.Num(); ++c)
		{
			ChainArr.AddString(Chains[c]);
		}

		FJsonObject Row;
		Row.SetStringField("name", TargetActor.GetName());
		Row.SetStringField("class", TargetActor.GetClass().GetName());
		Row.SetStringField("ownerWorld", OwnerWorldPath);
		Row.SetArrayField("rootChains", ChainArr);
		LeakedEntries.AddObject(Row);
	}
}

FJsonObject Report;
Report.SetStringField("activeWorld", CurrentWorldPath);
Report.SetNumberField("leakedPlayerControllers", LeakedPCs);
Report.SetNumberField("leakedHUDs", LeakedHUDs);
Report.SetArrayField("leakedEntries", LeakedEntries);

if (LeakedPCs > 0 || LeakedHUDs > 0)
{
	UE_LOGFMT(LogAngelscript, Warning, "Detected {} leaked PlayerControllers and {} leaked HUDs outside active world.", LeakedPCs, LeakedHUDs);
}
else
{
	UE_LOGFMT(LogAngelscript, Log, "PlayerController and HUD leak audit clean: zero instances outside the active world.");
}

CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
