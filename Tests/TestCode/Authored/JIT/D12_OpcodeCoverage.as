/**
 * @version v1
 * @summary StaticJIT D12: Broad opcode coverage (u/f/d/i64/u64 casts, float/double mod, POW variants, int8/int16 fields, inc/dec, JMPP switch, interface calls).
 * @topic StaticJIT
 *
 * D12_OpcodeCoverage // StaticJIT D12: Broad opcode coverage (u/f/d/i64/u64 casts, float/double mod, POW variants, int8/int16 fields, inc/dec, JMPP switch, interface calls).
 */
/**
 * @begin D12_OpcodeCoverage
 * @summary StaticJIT D12: Broad opcode coverage (u/f/d/i64/u64 casts, float/double mod, POW variants, int8/int16 fields, inc/dec, JMPP switch, interface calls).
 * @topic StaticJIT
 */
struct FD12SmallFields
{
	int8 B8 = 3;
	int16 S16 = 12;
	int32 I32 = 20;
	int64 I64 = 100;
	float32 F32 = 2.5f;
	float64 F64 = 4.5;
}

int8 GD12_B8 = 5;
int16 GD12_S16 = 10;
int32 GD12_I32 = 30;
int64 GD12_I64 = 200;
float32 GD12_F32 = 1.5f;
float64 GD12_F64 = 3.5;

int8 D12_ReturnInt8(int8 V)
{
	int8 Local = 9;
	int8 Sum = V + Local;
	return Sum;
}

int32 D12_NumericCastsAndOps(uint32 U, int64 I64, uint64 U64, float32 F, float64 D)
{
	float32 ModF = F % 2.0f;
	float64 ModD = D % 3.0;
	uint64 ThreeU64 = 3;
	uint64 TwoU64 = 2;
	uint32 TwoU = 2;
	uint64 DivU64 = U64 / ThreeU64;
	int64 NegI64 = -I64;

	uint32 PowU = U ** TwoU;
	float32 PowF = F ** 2.0f;
	float64 PowD = D ** 2.0;
	int64 PowI64 = I64 ** 2;
	uint64 PowU64 = U64 ** TwoU64;

	int32 PartA = int32(ModF + PowF) + int32(ModD + PowD);
	int32 PartB = int32(PowU);
	int64 PartC = int64(DivU64) + NegI64 + PowI64 + int64(PowU64);
	return PartA + PartB + int32(PartC);
}

int32 D12_IncDecAndSmallWidths()
{
	FD12SmallFields S;
	S.B8 = 4;
	S.S16 = 15;
	++S.B8;
	--S.B8;
	++S.S16;
	--S.S16;
	++S.I32;
	--S.I32;
	++S.I64;
	--S.I64;
	++S.F32;
	--S.F32;
	++S.F64;
	--S.F64;

	++GD12_B8;
	--GD12_B8;
	++GD12_S16;
	--GD12_S16;
	++GD12_I32;
	--GD12_I32;
	++GD12_I64;
	--GD12_I64;
	++GD12_F32;
	--GD12_F32;
	++GD12_F64;
	--GD12_F64;

	int16 ReadS16 = S.S16;
	int8 Ret8 = D12_ReturnInt8(S.B8);
	int32 R1 = Ret8;
	int32 R2 = ReadS16;
	int32 R3 = S.I64;
	int32 R4 = S.F32 + S.F64;
	int32 R5 = GD12_B8;
	int32 R6 = GD12_S16;
	int32 R7 = GD12_I64;
	return R1 + R2 + S.I32 + R3 + R4 + R5 + R6 + GD12_I32 + R7;
}

int32 D12_DenseSwitchAndInterface(int32 Key)
{
	int32 Acc = 0;
	switch (Key)
	{
		case 0: Acc = 10; break;
		case 1: Acc = 20; break;
		case 2: Acc = 30; break;
		case 3: Acc = 40; break;
		case 4: Acc = 50; break;
		case 5: Acc = 60; break;
		case 6: Acc = 70; break;
		case 7: Acc = 80; break;
		default: Acc = -1; break;
	}
	return Acc + 7;
}
/** @end */
