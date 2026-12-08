/**
 * @version v1
 * @summary Uses a fixed-seed FRandomStream to select a reproducible deterministic audit sample and verify repeatability.
 * @topic CodeMode
 * @topic CodeModeBind
 * @topic Status:SupportedNow
 * @topic Fixture:SharedOnly
 * @topic Access:ReadOnly
 * @topic ExpectedOutcome:ExecPassed
 * @topic Cap:DeterministicReporting
 *
 * sample-deterministic-random-subset
 */
/**
 * @begin sample-deterministic-random-subset
 * @summary Runs two identically seeded FRandomStream sequences over a 500-item candidate pool and verifies exact draw parity.
 * @topic CodeMode
 */
const int32 FixedSeed = 20260401;
const int32 PoolSize = 500;
const int32 SampleSize = 16;

FRandomStream FirstPass(FixedSeed);
FRandomStream SecondPass(FixedSeed);

int32 ExactMatchCount = 0;
int64 FirstChecksum = 0;
int64 SecondChecksum = 0;
FJsonArray SampledIndices;

for (int32 Step = 0; Step < SampleSize; ++Step)
{
	int32 PickA = FirstPass.RandRange(0, PoolSize - 1);
	int32 PickB = SecondPass.RandRange(0, PoolSize - 1);
	FirstChecksum += int64(PickA) * int64(Step + 1);
	SecondChecksum += int64(PickB) * int64(Step + 1);
	if (PickA == PickB)
	{
		ExactMatchCount += 1;
	}
	SampledIndices.AddNumber(PickA);
}

FJsonObject Report;
Report.SetNumberField("seed", FixedSeed);
Report.SetNumberField("sampleSize", SampleSize);
Report.SetNumberField("exactMatchCount", ExactMatchCount);
Report.SetBoolField("checksumsMatch", FirstChecksum == SecondChecksum);
Report.SetArrayField("sampledIndices", SampledIndices);

UE_LOGFMT(LogAngelscript, Log, "Deterministic FRandomStream check: matches={}/{}, checksum={}", ExactMatchCount, SampleSize, FirstChecksum);
CodeMode::SetResultJson(Report.SaveToString(false));
/** @end */
