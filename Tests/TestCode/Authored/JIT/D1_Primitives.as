/**
 * @version v1
 * @summary StaticJIT D1: Primitives, arithmetic, floats, bitwise, shifts, logic, casts, unsigned div/mod, int64.
 * @topic StaticJIT
 *
 * D1_Primitives // StaticJIT D1: Primitives, arithmetic, floats, bitwise, shifts, logic, casts, unsigned div/mod, int64.
 */
/**
 * @begin D1_Primitives
 * @summary StaticJIT D1: Primitives, arithmetic, floats, bitwise, shifts, logic, casts, unsigned div/mod, int64.
 * @topic StaticJIT
 */
int32 D1_IntArithmetic(int32 A, int32 B)
{
	int32 Sum = A + B;
	int32 Diff = A - B;
	int32 Prod = A * B;
	int32 Quot = B != 0 ? (A / B) : 0;
	int32 Rem = B != 0 ? (A % B) : 0;
	return Sum + Diff + Prod + Quot + Rem;
}

int32 D1_BitwiseAndShifts(int32 A, int32 B)
{
	int32 R = (A & B) ^ (A | B);
	R = (~R) & 0xFFFF;
	R = (R << 2) ^ (R >> 1);
	uint32 U = uint32(A);
	U = (U >>> 3) | (U << 1);
	return R + int32(U & 0xFF);
}

int32 D1_SmallIntegers(int32 Seed)
{
	int8 S8 = int8(Seed);
	uint8 U8 = uint8(Seed);
	int16 S16 = int16(Seed * 3);
	uint16 U16 = uint16(Seed * 5);
	return int32(S8) + int32(U8) + int32(S16) + int32(U16);
}

int64 D1_Int64Ops(int64 A, int64 B)
{
	int64 R = (A * 3) + (B - 7);
	R ^= (A << 4);
	return R + (B != 0 ? (A / B) : 0);
}

uint64 D1_UInt64Ops(uint64 A, uint64 B)
{
	uint64 R = (A + B) ^ (A >> 2);
	return R + (B != 0 ? (A % B) : 0);
}

float32 D1_Float32Ops(float32 A, float32 B)
{
	float32 X = (A * 2.5f) - (B * 0.5f);
	if (B != 0.0f)
	{
		X += A / B;
	}
	return X;
}

float64 D1_Float64Ops(float64 A, float64 B)
{
	float64 X = (A * 1.25) + (B * 3.5);
	if (A > B)
	{
		X -= B;
	}
	else
	{
		X += A;
	}
	return X;
}

bool D1_LogicAndShortCircuit(int32 A, int32 B)
{
	bool Cond1 = (A > 0) && (B != 0) && ((A / B) >= 2);
	bool Cond2 = (A < 0) || (B == 0) || ((A % B) == 0);
	bool XorVal = (Cond1 != Cond2);
	return !XorVal ? Cond1 : Cond2;
}

int32 D1_CompoundAssignAndIncDec(int32 X)
{
	int32 Acc = X;
	Acc += 10;
	Acc -= 3;
	Acc *= 2;
	Acc /= 3;
	Acc %= 17;
	Acc |= 4;
	Acc &= 31;
	Acc ^= 1;
	int32 Pre = ++Acc;
	int32 Post = Acc++;
	int32 PreDec = --Acc;
	int32 PostDec = Acc--;
	return Acc + Pre + Post + PreDec + PostDec;
}

int32 D1_TernaryAndCasts(float32 F, int32 Mode)
{
	int32 AsInt = int32(F);
	float64 AsDouble = float64(F) * 2.0;
	int32 FromDouble = int32(AsDouble);
	return Mode == 0 ? AsInt : (Mode == 1 ? FromDouble : (AsInt + FromDouble));
}

int32 D1_UnsignedDivMod(int32 RawA, int32 RawB)
{
	uint32 UA = uint32(RawA);
	uint32 UB = uint32(RawB);
	uint32 Q = UB != 0 ? (UA / UB) : 0;
	uint32 R = UB != 0 ? (UA % UB) : 0;
	uint32 Shifted = UA >> 2;
	return int32((Q ^ R) + Shifted);
}

int64 D1_Int64BitwiseAndMod(int64 A, int64 B)
{
	int64 Mod = B != 0 ? (A % B) : 0;
	int64 And = A & B;
	int64 Or = A | B;
	int64 Not = ~B;
	int64 ArithShift = A >>> 3;
	int64 LogicShift = A >> 3;
	return Mod + And + Or + (Not & 0xFF) + ArithShift + LogicShift;
}
/** @end */
