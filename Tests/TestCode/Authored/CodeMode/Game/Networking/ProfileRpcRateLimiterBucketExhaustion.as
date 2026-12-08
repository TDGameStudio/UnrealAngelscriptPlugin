/**
 * @version v1
 * @summary Inspect server per-connection RPC rate-limiter token buckets to detect legitimate gameplay bursts hitting throttle caps.
 * @topic CodeMode
 * @topic CodeModeGame
 * @topic Status:PendingBind
 * @topic Fixture:RuntimeGameWorld
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:ClangAutoBind
 * @topic Cap:RuntimeDeepDebug
 *
 * profile-rpc-rate-limiter-bucket-exhaustion
 */
/**
 * @begin profile-rpc-rate-limiter-bucket-exhaustion
 * @summary Query server RPC rate-limiter bucket levels and throttled call counts per client connection.
 * @topic CodeMode
 */
UWorld World = GetCurrentWorld();
if (World == nullptr)
{
	Throw("No active UWorld for RPC rate-limiter bucket audit.");
}

UNetDriver NetDriver = World.GetNetDriver();
if (NetDriver == nullptr)
{
	Throw("Active UNetDriver is required for rate-limiter diagnostics.");
}

const float32 LowTokenRatio = 0.2f;
TArray<FRpcRateLimitBucketStat> Buckets = NetDebug::GetRpcRateLimitStats(NetDriver);

int32 TotalThrottledCalls = 0;
int32 ExhaustedClientCount = 0;
FJsonArray PressuredBuckets;

for (int32 BIdx = 0; BIdx < Buckets.Num(); ++BIdx)
{
	FRpcRateLimitBucketStat Bucket = Buckets[BIdx];
	TotalThrottledCalls += Bucket.ThrottledCallCount;

	float32 RemainingRatio = Bucket.MaxBucketTokens > 0.0f
		? Bucket.CurrentBucketTokens / Bucket.MaxBucketTokens
		: 0.0f;

	if (Bucket.ThrottledCallCount > 0 || RemainingRatio <= LowTokenRatio)
	{
		if (Bucket.CurrentBucketTokens <= 0.0f)
		{
			ExhaustedClientCount += 1;
		}
		FJsonObject Item;
		Item.SetStringField("clientAddress", Bucket.ClientAddress);
		Item.SetStringField("bucketCategory", Bucket.CategoryName);
		Item.SetNumberField("remainingTokens", Bucket.CurrentBucketTokens);
		Item.SetNumberField("maxTokens", Bucket.MaxBucketTokens);
		Item.SetNumberField("throttledCalls", Bucket.ThrottledCallCount);
		PressuredBuckets.AddObject(Item);
	}
}

FJsonObject Report;
Report.SetNumberField("evaluatedBuckets", Buckets.Num());
Report.SetNumberField("totalThrottledCalls", TotalThrottledCalls);
Report.SetNumberField("exhaustedClientCount", ExhaustedClientCount);
Report.SetArrayField("pressuredBuckets", PressuredBuckets);

UE_LOGFMT(LogAngelscript, Log, "RPC rate limiter: {} buckets checked, {} throttled calls, {} exhausted.", Buckets.Num(), TotalThrottledCalls, ExhaustedClientCount);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
