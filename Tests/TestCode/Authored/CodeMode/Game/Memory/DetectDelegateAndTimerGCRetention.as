/**
 * @version v1
 * @summary Detect actors retained in memory by active FTimerManager handles or cross-lifetime multicast delegate bindings.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-delegate-and-timer-gc-retention
 */
/**
 * @begin detect-delegate-and-timer-gc-retention
 * @summary Searches reference chains for pending-destroy or hidden actors to identify FTimerManager or delegate references preventing GC.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld available for delegate and timer GC retention audit.");
}

int32 ArrayNum = GUObjectArray::GetObjectArrayNum();
int32 TimerRetainedCount = 0;
int32 DelegateRetainedCount = 0;
FJsonArray RetainedActors;

for (int32 Idx = 0; Idx < ArrayNum; ++Idx)
{
	UObject Obj = GUObjectArray::IndexToObject(Idx);
	if (Obj == nullptr || GUObjectArray::IsUnreachable(Idx))
	{
		continue;
	}

	AActor ActorObj = Cast<AActor>(Obj);
	if (ActorObj == nullptr || ActorObj.HasAnyFlags(EObjectFlags::RF_ClassDefaultObject))
	{
		continue;
	}

	if (!ActorObj.IsActorBeingDestroyed() && !GUObjectArray::IsGarbage(Idx))
	{
		continue;
	}

	TArray<FString> Chains;
	GCDebug::FindReferenceChains(ActorObj, EReferenceChainSearchMode::Shortest, Chains);

	bool bHitTimer = false;
	bool bHitDelegate = false;
	FString MatchedChain;

	for (int32 c = 0; c < Chains.Num(); ++c)
	{
		if (Chains[c].Contains("TimerManager"))
		{
			bHitTimer = true;
			MatchedChain = Chains[c];
		}
		if (Chains[c].Contains("Delegate") || Chains[c].Contains("MulticastInlineDelegate"))
		{
			bHitDelegate = true;
			MatchedChain = Chains[c];
		}
	}

	if (bHitTimer || bHitDelegate)
	{
		if (bHitTimer)
		{
			TimerRetainedCount += 1;
		}
		if (bHitDelegate)
		{
			DelegateRetainedCount += 1;
		}

		if (RetainedActors.Num() < 25)
		{
			FJsonObject Row;
			Row.SetStringField("actor", ActorObj.GetName());
			Row.SetStringField("class", ActorObj.GetClass().GetName());
			Row.SetBoolField("timerRetained", bHitTimer);
			Row.SetBoolField("delegateRetained", bHitDelegate);
			Row.SetStringField("chain", MatchedChain);
			RetainedActors.AddObject(Row);
		}
	}
}

FJsonObject Report;
Report.SetStringField("world", World.GetName());
Report.SetNumberField("timerRetainedActors", TimerRetainedCount);
Report.SetNumberField("delegateRetainedActors", DelegateRetainedCount);
Report.SetArrayField("retainedSamples", RetainedActors);

UE_LOGFMT(LogAngelscript, Log, "Timer/delegate GC retention audit: {} timer-retained and {} delegate-retained destroying actors.", TimerRetainedCount, DelegateRetainedCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
