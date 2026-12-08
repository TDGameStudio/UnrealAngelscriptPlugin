/**
 * @version v1
 * @summary Inspect FSeamlessTravelHandler state and persisted travel actors to catch leaked or duplicated actors across map transitions.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * check-seamless-travel-actor-persistence
 */
/**
 * @begin check-seamless-travel-actor-persistence
 * @summary Query world SeamlessTravelHandler status, transition map state, and GetSeamlessTravelActorList persistence counts.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for seamless travel persistence audit.");
}

FSeamlessTravelDiagnostics Diag = NetDebug::GetSeamlessTravelDiagnostics(World);

TMap<FString, int32> PersistedClassCounts;
FJsonArray UnexpectedActors;

for (int32 AIdx = 0; AIdx < Diag.PersistedActors.Num(); ++AIdx)
{
	FSeamlessTravelActorEntry Entry = Diag.PersistedActors[AIdx];
	int32 Prev = PersistedClassCounts.Contains(Entry.ActorClassName) ? PersistedClassCounts[Entry.ActorClassName] : 0;
	PersistedClassCounts.Add(Entry.ActorClassName, Prev + 1);

	if (Entry.bIsDuplicatePlayerState || Entry.bMissingOwnerAfterTravel || Entry.bUnexpectedNonTravelClass)
	{
		FJsonObject Item;
		Item.SetStringField("actor", Entry.ActorName);
		Item.SetStringField("class", Entry.ActorClassName);
		Item.SetBoolField("duplicatePlayerState", Entry.bIsDuplicatePlayerState);
		Item.SetBoolField("missingOwner", Entry.bMissingOwnerAfterTravel);
		Item.SetBoolField("unexpectedClass", Entry.bUnexpectedNonTravelClass);
		UnexpectedActors.AddObject(Item);
	}
}

FJsonObject ClassBreakdown;
for (auto& __Pair : PersistedClassCounts)
{
	auto ClassName = __Pair.Key;
	auto Count = __Pair.Value;
	ClassBreakdown.SetNumberField(ClassName, Count);
}

FJsonObject Report;
Report.SetBoolField("isInSeamlessTravel", Diag.bIsInSeamlessTravel);
Report.SetStringField("currentMap", Diag.CurrentMapName);
Report.SetStringField("transitionMap", Diag.TransitionMapName);
Report.SetStringField("destinationMap", Diag.DestinationMapName);
Report.SetNumberField("persistedActorCount", Diag.PersistedActors.Num());
Report.SetObjectField("persistedByClass", ClassBreakdown);
Report.SetArrayField("anomalousPersistedActors", UnexpectedActors);

UE_LOGFMT(LogAngelscript, Log, "Seamless travel: active={}, persistedActors={}, anomalies={}.", Diag.bIsInSeamlessTravel, Diag.PersistedActors.Num(), UnexpectedActors.Num());
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
