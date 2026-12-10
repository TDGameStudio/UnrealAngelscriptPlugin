/**
 * @summary TOptional Angelscript-native const&, inout&, and return round-trip tests.
 * @topic Containers, TOptional, GameTest, RoundTrip
 */

/**
 * @begin TOptionalRoundTrip
 * @summary TOptional round-trip across const&, inout&, and return directions.
 */
bool EchoSetOptional(const TOptional<int32>& Value)
{
	return Value.IsSet() && Value.GetValue() == 42;
}

bool EchoUnsetOptional(const TOptional<int32>& Value)
{
	return !Value.IsSet() && Value.Get(7) == 7;
}

TOptional<int32> ProduceOptional(bool bProduce)
{
	TOptional<int32> Result;
	if (bProduce)
	{
		Result.Set(42);
	}
	return Result;
}

bool ConsumeProducedOptionalBothBranches()
{
	TOptional<int32> Present = ProduceOptional(true);
	if (!Present.IsSet() || Present.Get(7) != 42)
	{
		return false;
	}

	TOptional<int32> Absent = ProduceOptional(false);
	return !Absent.IsSet() && Absent.Get(7) == 7;
}

void ConsumeAndClear(TOptional<int32>& Value)
{
	Value.Reset();
}

bool Verify_TOptionalRoundTrip()
{
	TOptional<int32> SetOpt;
	SetOpt.Set(42);
	if (!EchoSetOptional(SetOpt)) return false;

	TOptional<int32> UnsetOpt;
	if (!EchoUnsetOptional(UnsetOpt)) return false;

	if (!ConsumeProducedOptionalBothBranches()) return false;

	ConsumeAndClear(SetOpt);
	return !SetOpt.IsSet() && SetOpt.Get(7) == 7;
}
/** @end */
