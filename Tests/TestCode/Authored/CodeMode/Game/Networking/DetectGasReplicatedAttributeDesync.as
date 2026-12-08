/**
 * @version v1
 * @summary Compare server and client GAS UAttributeSet values across PIE worlds to detect replicated attribute prediction drift.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * detect-gas-replicated-attribute-desync
 */
/**
 * @begin detect-gas-replicated-attribute-desync
 * @summary Diff active UAttributeSet base and current values between PIE server and client worlds for matched replicated pawns.
 * @topic CodeMode
 */
TArray<UWorld> Worlds = Engine::GetAllWorlds();

UWorld ServerWorld = nullptr;
UWorld ClientWorld = nullptr;

for (int32 WIdx = 0; WIdx < Worlds.Num(); ++WIdx)
{
	UWorld Candidate = Worlds[WIdx];
	if (Candidate == nullptr || Candidate.GetWorldType() != EWorldType::PIE)
	{
		continue;
	}
	ENetMode Mode = Candidate.GetNetMode();
	if ((Mode == ENetMode::NM_DedicatedServer || Mode == ENetMode::NM_ListenServer) && ServerWorld == nullptr)
	{
		ServerWorld = Candidate;
	}
	else if (Mode == ENetMode::NM_Client && ClientWorld == nullptr)
	{
		ClientWorld = Candidate;
	}
}

if (ServerWorld == nullptr || ClientWorld == nullptr)
{
	Throw("Both a PIE Server world and a PIE Client world are required for GAS attribute desync diffing.");
}

const float32 AttributeTolerance = 0.05f;
TArray<FGasAttributeDiff> Diffs = GASDebug::DiffReplicatedAttributesAcrossWorlds(ServerWorld, ClientWorld, AttributeTolerance);

int32 BaseValueMismatches = 0;
int32 CurrentValueMismatches = 0;
FJsonArray DesyncEntries;

for (int32 DIdx = 0; DIdx < Diffs.Num(); ++DIdx)
{
	FGasAttributeDiff D = Diffs[DIdx];
	if (FMath::Abs(D.ServerBaseValue - D.ClientBaseValue) > AttributeTolerance)
	{
		BaseValueMismatches += 1;
	}
	if (FMath::Abs(D.ServerCurrentValue - D.ClientCurrentValue) > AttributeTolerance)
	{
		CurrentValueMismatches += 1;
	}

	FJsonObject Entry;
	Entry.SetStringField("actorName", D.ActorName);
	Entry.SetStringField("attributeSet", D.AttributeSetClass);
	Entry.SetStringField("attributeName", D.AttributeName);
	Entry.SetNumberField("serverBase", D.ServerBaseValue);
	Entry.SetNumberField("clientBase", D.ClientBaseValue);
	Entry.SetNumberField("serverCurrent", D.ServerCurrentValue);
	Entry.SetNumberField("clientCurrent", D.ClientCurrentValue);
	Entry.SetNumberField("unackedPredictionEffects", D.ClientPendingPredictedEffects);
	DesyncEntries.AddObject(Entry);
}

FJsonObject Report;
Report.SetNumberField("totalAttributeDesyncs", Diffs.Num());
Report.SetNumberField("baseValueMismatches", BaseValueMismatches);
Report.SetNumberField("currentValueMismatches", CurrentValueMismatches);
Report.SetArrayField("desyncEntries", DesyncEntries);

UE_LOGFMT(LogAngelscript, Log, "GAS attribute parity: {} desyncs found (base={}, current={}).", Diffs.Num(), BaseValueMismatches, CurrentValueMismatches);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
