/**
 * @summary Pure composite TOptional lifecycle sequence scenarios (JIT-eligible).
 * @topic Containers, TOptional, GameTest, Advance, JIT, IsolatedEngine
 */

/**
 * @begin TOptionalSequence
 * @summary Multi-step set/reset cycles, stateful mutation, latest-assign, and out-param fill.
 */
bool RepeatedSetResetCyclesKeepStateCorrect()
{
	TOptional<int32> Opt;

	Opt.Set(1);
	if (!Opt.IsSet() || Opt.GetValue() != 1)
	{
		return false;
	}

	Opt.Reset();
	if (Opt.IsSet())
	{
		return false;
	}

	Opt.Set(2);
	if (!Opt.IsSet() || Opt.GetValue() != 2)
	{
		return false;
	}

	Opt.Reset();
	if (Opt.IsSet())
	{
		return false;
	}

	Opt.Set(3);
	return Opt.IsSet() && Opt.GetValue() == 3;
}

bool OptionalCarriedAcrossSteps()
{
	TOptional<int32> Opt;

	Opt.Set(10);
	if (Opt.Get(-1) != 10)
	{
		return false;
	}

	Opt.GetValue() += 5;
	if (Opt.Get(-1) != 15)
	{
		return false;
	}

	Opt.Reset();
	return Opt.Get(-1) == -1;
}

bool LatestAssignWins()
{
	TOptional<int32> Opt;
	Opt = 1;
	Opt = 2;
	Opt = 3;
	return Opt.IsSet() && Opt.GetValue() == 3;
}

void SetOnBehalfOfCaller(TOptional<int32>& Value)
{
	Value.Set(99);
}

bool Verify_TOptionalSequence()
{
	if (!RepeatedSetResetCyclesKeepStateCorrect()) return false;
	if (!OptionalCarriedAcrossSteps()) return false;
	if (!LatestAssignWins()) return false;

	TOptional<int32> OutOpt;
	SetOnBehalfOfCaller(OutOpt);
	return OutOpt.IsSet() && OutOpt.GetValue() == 99;
}
/** @end */
