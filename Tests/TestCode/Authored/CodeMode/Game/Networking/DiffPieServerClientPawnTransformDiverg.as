/**
 * @version v1
 * @summary Measure Euclidean location and yaw divergence between PIE Server and PIE Client pawns paired by FNetworkGUID.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * diff-pie-server-client-pawn-transform-diverg
 */
/**
 * @begin diff-pie-server-client-pawn-transform-diverg
 * @summary Compute position error in centimeters and yaw error in degrees for every PIE Server-Client pawn pair to catch movement desync.
 * @topic CodeMode
 */
TArray<FWorldContext> Contexts = GEngine.GetWorldContexts();
UWorld ServerWorld = nullptr;
TArray<UWorld> ClientWorlds;

for (int32 Index = 0; Index < Contexts.Num(); ++Index)
{
	UWorld Candidate = Contexts[Index].World();
	if (Candidate == nullptr || Candidate.GetWorldType() != EWorldType::PIE)
	{
		continue;
	}

	if (Candidate.GetNetMode() == ENetMode::NM_DedicatedServer || Candidate.GetNetMode() == ENetMode::NM_ListenServer)
	{
		ServerWorld = Candidate;
	}
	else if (Candidate.GetNetMode() == ENetMode::NM_Client)
	{
		ClientWorlds.Add(Candidate);
	}
}

if (ServerWorld == nullptr || ClientWorlds.Num() == 0)
{
	Throw("Requires active PIE Server and PIE Client worlds for pawn transform divergence check.");
}

const float32 MaxAllowedDistanceCm = 50.0f;
const float32 MaxAllowedYawDeg = 10.0f;

UNetDriver ServerDriver = ServerWorld.GetNetDriver();
TArray<APawn> ServerPawns;
NetDebug::GetWorldPawns(ServerWorld, ServerPawns);

float32 MaxDistanceObserved = 0.0f;
int32 DivergentPairs = 0;
FJsonArray DivergentEntries;

for (int32 ClientIdx = 0; ClientIdx < ClientWorlds.Num(); ++ClientIdx)
{
	UWorld ClientWorld = ClientWorlds[ClientIdx];
	UNetDriver ClientDriver = ClientWorld.GetNetDriver();
	if (ServerDriver == nullptr || ClientDriver == nullptr)
	{
		continue;
	}

	for (int32 PawnIdx = 0; PawnIdx < ServerPawns.Num(); ++PawnIdx)
	{
		APawn ServerPawn = ServerPawns[PawnIdx];
		if (ServerPawn == nullptr)
		{
			continue;
		}

		uint32 NetGuid = NetDebug::GetObjectNetGuid(ServerDriver, ServerPawn);
		APawn ClientPawn = Cast<APawn>(NetDebug::FindObjectByNetGuid(ClientDriver, NetGuid));
		if (ClientPawn == nullptr)
		{
			continue;
		}

		float32 DistCm = ServerPawn.GetActorLocation().Distance(ClientPawn.GetActorLocation());
		float32 YawDelta = FMath::Abs(FMath::FindDeltaAngleDegrees(ServerPawn.GetActorRotation().Yaw, ClientPawn.GetActorRotation().Yaw));

		if (DistCm > MaxDistanceObserved)
		{
			MaxDistanceObserved = DistCm;
		}

		if (DistCm > MaxAllowedDistanceCm || YawDelta > MaxAllowedYawDeg)
		{
			DivergentPairs += 1;
			FJsonObject Item;
			Item.SetStringField("clientWorld", ClientWorld.GetName().ToString());
			Item.SetStringField("pawn", ServerPawn.GetActorNameOrLabel());
			Item.SetNumberField("distanceErrorCm", DistCm);
			Item.SetNumberField("yawErrorDeg", YawDelta);
			DivergentEntries.AddObject(Item);
		}
	}
}

FJsonObject Report;
Report.SetNumberField("serverPawnCount", ServerPawns.Num());
Report.SetNumberField("maxDistanceErrorCm", MaxDistanceObserved);
Report.SetNumberField("divergentPairCount", DivergentPairs);
Report.SetArrayField("divergentPairs", DivergentEntries);

UE_LOGFMT(LogAngelscript, Log, "PIE pawn transform diff: max error={} cm, {} pairs exceeded thresholds.", MaxDistanceObserved, DivergentPairs);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
