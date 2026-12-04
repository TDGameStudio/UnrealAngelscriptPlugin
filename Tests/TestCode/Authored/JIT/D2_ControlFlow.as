/**
 * @version v1
 * @summary StaticJIT D2: Control flow, loops, switch, enum switch, shadowing, early return cleanup.
 * @topic StaticJIT
 *
 * D2_ControlFlow // StaticJIT D2: Control flow, loops, switch, enum switch, shadowing, early return cleanup.
 */
/**
 * @begin D2_ControlFlow
 * @summary StaticJIT D2: Control flow, loops, switch, enum switch, shadowing, early return cleanup.
 * @topic StaticJIT
 */
enum ED2Mode
{
	ModeZero = 0,
	ModeOne = 1,
	ModeTwo = 2,
	ModeThree = 3
}

int32 D2_ForNestedBreakContinue(int32 Rows, int32 Cols)
{
	int32 Total = 0;
	for (int32 r = 0; r < Rows; ++r)
	{
		if (r == 2)
		{
			continue;
		}
		for (int32 c = 0; c < Cols; ++c)
		{
			if (c == 3)
			{
				break;
			}
			Total += (r * 10) + c;
		}
	}
	return Total;
}

int32 D2_DoWhileLoop(int32 Start)
{
	int32 Count = 0;
	int32 Cur = Start;
	do
	{
		Count += Cur;
		Cur -= 2;
	}
	while (Cur > 0);
	return Count;
}

int32 D2_SwitchNegativeAndDefault(int32 Val)
{
	int32 Out = 0;
	switch (Val)
	{
	case -2:
		Out = 200;
		break;
	case -1:
		Out = 100;
		break;
	case 0:
		Out = 1;
		break;
	case 1:
	case 2:
		Out = Val * 10;
		break;
	default:
		Out = -99;
		break;
	}
	return Out;
}

int32 D2_SwitchEnum(int32 RawMode)
{
	ED2Mode M = ED2Mode(RawMode);
	switch (M)
	{
	case ED2Mode::ModeZero: return 11;
	case ED2Mode::ModeOne: return 22;
	case ED2Mode::ModeTwo: return 33;
	case ED2Mode::ModeThree: return 44;
	default: return -1;
	}
}

int32 D2_DeepScopesAndShadowing(int32 X)
{
	int32 Acc = X;
	{
		int32 Inner = Acc * 2;
		{
			int32 Deep = Inner + 5;
			Acc += Deep;
		}
		Acc += Inner;
	}
	return Acc;
}

int32 D2_EarlyReturnWithContainerCleanup(int32 Mode)
{
	TArray<int32> Temp;
	Temp.Add(10);
	Temp.Add(20);
	if (Mode == 0)
	{
		return Temp.Num();
	}
	Temp.Add(30);
	if (Mode == 1)
	{
		return Temp[0] + Temp[2];
	}
	return Temp[1] * Temp.Num();
}
/** @end */
