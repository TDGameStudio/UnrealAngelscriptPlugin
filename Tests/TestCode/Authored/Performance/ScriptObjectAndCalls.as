/**
 * @version v1
 * @summary Performance benchmark: Script OOP, properties, globals, virtual/interface dispatch, SRET, assign, alloc churn, dense switch, int64/math.
 * @topic Performance
 *
 * ScriptObjectAndCalls // Performance benchmark: Script OOP, properties, globals, virtual/interface dispatch, SRET, assign, alloc churn, dense switch, int64/math.
 */
/**
 * @begin ScriptObjectAndCalls
 * @summary Performance benchmark: Script OOP, properties, globals, virtual/interface dispatch, SRET, assign, alloc churn, dense switch, int64/math.
 * @topic Performance
 */
int32 GPerfGlobalA = 0;
int32 GPerfGlobalB = 0;

struct FPerfScriptVec3
{
	int32 X = 0;
	int32 Y = 0;
	int32 Z = 0;
}

struct FPerfScriptPayload
{
	int32 F0 = 0;
	int32 F1 = 0;
	int32 F2 = 0;
	int32 F3 = 0;
	int32 F4 = 0;
	int32 F5 = 0;
}

struct FPerfChurnBox
{
	int32 Tag = 0;
	TArray<int32> Data;
}

class UPerfScriptFields : UObject
{
	int32 A = 1;
	int32 B = 2;
	int32 C = 3;

	int32 RunThisPropLoop(int32 Loop)
	{
		this.A = 1;
		this.B = 2;
		this.C = 3;
		int32 Acc = 0;
		for (int32 i = 0; i < Loop; ++i)
		{
			this.A = this.A + (i & 7);
			this.B = this.B + (this.A & 15);
			this.C = this.C + (this.B & 3);
			Acc += (this.A ^ this.B) + this.C;
		}
		return Acc;
	}
}

class UPerfPolyBase : UObject
{
	int32 Bias = 3;

	UFUNCTION(BlueprintEvent)
	int32 Step(int32 X) const
	{
		return X + Bias;
	}
}

class UPerfPolyDerived : UPerfPolyBase
{
	int32 Scale = 2;

	UFUNCTION(BlueprintOverride)
	int32 Step(int32 X) const
	{
		return (X * Scale) + Bias;
	}
}

class UPerfDispatchBase : UObject
{
	UFUNCTION(BlueprintEvent)
	int32 Eval(int32 X) const
	{
		return X;
	}
}

class UPerfDispatchImplA : UPerfDispatchBase
{
	int32 Offset = 5;

	UFUNCTION(BlueprintOverride)
	int32 Eval(int32 X) const
	{
		return (X & 31) + Offset;
	}
}

class UPerfDispatchImplB : UPerfDispatchBase
{
	int32 Offset = 11;

	UFUNCTION(BlueprintOverride)
	int32 Eval(int32 X) const
	{
		return ((X & 15) * 3) + Offset;
	}
}

int32 DispatchEvalHelper(const UPerfDispatchBase D, int32 X)
{
	return D.Eval(X);
}

FPerfScriptVec3 MakePerfVec3(int32 i)
{
	FPerfScriptVec3 Out;
	Out.X = i + 1;
	Out.Y = (i & 15) + 2;
	Out.Z = (i & 7) + 3;
	return Out;
}

int32 Perf_ScriptClassProp(int32 Loop)
{
	UPerfScriptFields Obj = Cast<UPerfScriptFields>(NewObject(nullptr, UPerfScriptFields::StaticClass()));
	Obj.A = 1;
	Obj.B = 2;
	Obj.C = 3;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Obj.A = Obj.A + (i & 7);
		Obj.B = Obj.B + (Obj.A & 15);
		Obj.C = Obj.C + (Obj.B & 3);
		Acc += (Obj.A ^ Obj.B) + Obj.C;
	}
	return Acc;
}

int32 Perf_ScriptThisProp(int32 Loop)
{
	UPerfScriptFields Obj = Cast<UPerfScriptFields>(NewObject(nullptr, UPerfScriptFields::StaticClass()));
	return Obj.RunThisPropLoop(Loop);
}

int32 Perf_ScriptGlobalVar(int32 Loop)
{
	GPerfGlobalA = 1;
	GPerfGlobalB = 3;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		GPerfGlobalA = GPerfGlobalA + (i & 7) + 1;
		GPerfGlobalB = GPerfGlobalB ^ (GPerfGlobalA & 255);
		Acc += GPerfGlobalA + GPerfGlobalB;
	}
	return Acc;
}

int32 Perf_ScriptMethodCall(int32 Loop)
{
	UPerfPolyDerived Der = Cast<UPerfPolyDerived>(NewObject(nullptr, UPerfPolyDerived::StaticClass()));
	Der.Bias = 3;
	Der.Scale = 2;
	UPerfPolyBase Base = Der;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Acc += Base.Step(i & 63);
	}
	return Acc;
}

int32 Perf_ScriptInterfaceCall(int32 Loop)
{
	UPerfDispatchImplA ImplA = Cast<UPerfDispatchImplA>(NewObject(nullptr, UPerfDispatchImplA::StaticClass()));
	UPerfDispatchImplB ImplB = Cast<UPerfDispatchImplB>(NewObject(nullptr, UPerfDispatchImplB::StaticClass()));
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		if ((i & 1) == 0)
		{
			Acc += DispatchEvalHelper(ImplA, i);
		}
		else
		{
			Acc += DispatchEvalHelper(ImplB, i);
		}
	}
	return Acc;
}

int32 Perf_ScriptReturnByValue(int32 Loop)
{
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		FPerfScriptVec3 V = MakePerfVec3(i);
		Acc += V.X + V.Y * 2 + V.Z * 3;
	}
	return Acc;
}

int32 Perf_ScriptObjectAssign(int32 Loop)
{
	FPerfScriptPayload Src;
	FPerfScriptPayload Dst;
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		Src.F0 = i;
		Src.F1 = i + 1;
		Src.F2 = i + 2;
		Src.F3 = i + 3;
		Src.F4 = i + 4;
		Src.F5 = i + 5;
		Dst = Src;
		Acc += Dst.F0 + Dst.F3 + Dst.F5;
	}
	return Acc;
}

int32 Perf_ScriptAllocChurn(int32 Loop)
{
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		FPerfChurnBox Box;
		Box.Tag = i & 15;
		Box.Data.Add(i & 7);
		Box.Data.Add((i + 1) & 7);
		Box.Data.Add((i + 2) & 7);
		Box.Data.Add((i + 3) & 7);
		Acc += Box.Tag + Box.Data[0] + Box.Data[3];
	}
	return Acc;
}

int32 Perf_DenseSwitch(int32 Loop)
{
	int32 Acc = 0;
	for (int32 i = 0; i < Loop; ++i)
	{
		int32 CaseIdx = i & 15;
		switch (CaseIdx)
		{
			case 0:  Acc += 3; break;
			case 1:  Acc += 7; break;
			case 2:  Acc += 11; break;
			case 3:  Acc += 13; break;
			case 4:  Acc += 17; break;
			case 5:  Acc += 19; break;
			case 6:  Acc += 23; break;
			case 7:  Acc += 29; break;
			case 8:  Acc += 31; break;
			case 9:  Acc += 37; break;
			case 10: Acc += 41; break;
			case 11: Acc += 43; break;
			case 12: Acc += 47; break;
			case 13: Acc += 53; break;
			case 14: Acc += 59; break;
			case 15: Acc += 61; break;
			default: Acc += 1; break;
		}
	}
	return Acc;
}

int32 Perf_Int64AndMath(int32 Loop)
{
	int64 Acc64 = 17;
	float64 AccF = 0.5;
	for (int32 i = 1; i <= Loop; ++i)
	{
		int64 V = int64(i) * 131 + 7;
		int64 D = int64((i & 15) + 3);
		int64 Q = V / D;
		int64 R = V % D;
		Acc64 = (Acc64 ^ ((Q << 3) | (R & 7))) + (V >> 2);
		AccF += float64(i & 31) * 0.25 - float64(i & 7) * 0.125;
	}
	return int32(Acc64 & 0x7FFFFFFF) + int32(AccF);
}
/** @end */
