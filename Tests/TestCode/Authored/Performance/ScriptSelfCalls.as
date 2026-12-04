/**
 * @version v1
 * @summary Performance benchmark: Script-to-script call overhead (Empty, Add, Sub, Mul, Div).
 * @topic Performance
 *
 * ScriptSelfCalls // Performance benchmark: Script-to-script call overhead (Empty, Add, Sub, Mul, Div).
 */
/**
 * @begin ScriptSelfCalls
 * @summary Performance benchmark: Script-to-script call overhead (Empty, Add, Sub, Mul, Div).
 * @topic Performance
 */
int32 Empty()
{
	return 1;
}

int32 Add(int32 A, int32 B)
{
	return A + B;
}

int32 Sub(int32 A, int32 B)
{
	return A - B;
}

int32 Mul(int32 A, int32 B)
{
	return A * B;
}

int32 Div(int32 A, int32 B)
{
	return A / B;
}

int32 Perf_EmptyCall(int32 Loop)
{
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Empty();
	}
	return Acc;
}

int32 Perf_AddCall(int32 Loop)
{
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc = Add(Acc, (i & 7) + 1);
	}
	return Acc;
}

int32 Perf_SubCall(int32 Loop)
{
	int32 Acc = Loop * 4;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc = Sub(Acc, (i & 7) + 1);
	}
	return Acc;
}

int32 Perf_MulCall(int32 Loop)
{
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Mul((i & 15) + 1, (i & 7) + 2);
	}
	return Acc;
}

int32 Perf_DivCall(int32 Loop)
{
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Div((i & 1023) + 17, (i & 7) + 2);
	}
	return Acc;
}
/** @end */
