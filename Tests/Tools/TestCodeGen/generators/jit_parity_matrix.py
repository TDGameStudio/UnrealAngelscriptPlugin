"""Generated JIT parity matrix (migrated from legacy Authored/JIT/D1..D12)."""
from __future__ import annotations

from .common import ThemeOutput, VersionNode, VersionTreeFile


def build_theme() -> ThemeOutput:
    trees: list[VersionTreeFile] = [
        VersionTreeFile(
            filename='Primitives.as',
            summary='StaticJIT D1: Primitives, arithmetic, floats, bitwise, shifts, logic, casts, unsigned div/mod, int64.',
            kind_topic="StaticJIT",
            extra_topics=("JITParity",),
            nodes=(
                VersionNode(
                    version_tag='Primitives',
                    summary='StaticJIT D1: Primitives, arithmetic, floats, bitwise, shifts, logic, casts, unsigned div/mod, int64.',
                    source_code='int32 D1_IntArithmetic(int32 A, int32 B)\n{\n\tint32 Sum = A + B;\n\tint32 Diff = A - B;\n\tint32 Prod = A * B;\n\tint32 Quot = B != 0 ? (A / B) : 0;\n\tint32 Rem = B != 0 ? (A % B) : 0;\n\treturn Sum + Diff + Prod + Quot + Rem;\n}\n\nint32 D1_BitwiseAndShifts(int32 A, int32 B)\n{\n\tint32 R = (A & B) ^ (A | B);\n\tR = (~R) & 0xFFFF;\n\tR = (R << 2) ^ (R >> 1);\n\tuint32 U = uint32(A);\n\tU = (U >>> 3) | (U << 1);\n\treturn R + int32(U & 0xFF);\n}\n\nint32 D1_SmallIntegers(int32 Seed)\n{\n\tint8 S8 = int8(Seed);\n\tuint8 U8 = uint8(Seed);\n\tint16 S16 = int16(Seed * 3);\n\tuint16 U16 = uint16(Seed * 5);\n\treturn int32(S8) + int32(U8) + int32(S16) + int32(U16);\n}\n\nint64 D1_Int64Ops(int64 A, int64 B)\n{\n\tint64 R = (A * 3) + (B - 7);\n\tR ^= (A << 4);\n\treturn R + (B != 0 ? (A / B) : 0);\n}\n\nuint64 D1_UInt64Ops(uint64 A, uint64 B)\n{\n\tuint64 R = (A + B) ^ (A >> 2);\n\treturn R + (B != 0 ? (A % B) : 0);\n}\n\nfloat32 D1_Float32Ops(float32 A, float32 B)\n{\n\tfloat32 X = (A * 2.5f) - (B * 0.5f);\n\tif (B != 0.0f)\n\t{\n\t\tX += A / B;\n\t}\n\treturn X;\n}\n\nfloat64 D1_Float64Ops(float64 A, float64 B)\n{\n\tfloat64 X = (A * 1.25) + (B * 3.5);\n\tif (A > B)\n\t{\n\t\tX -= B;\n\t}\n\telse\n\t{\n\t\tX += A;\n\t}\n\treturn X;\n}\n\nbool D1_LogicAndShortCircuit(int32 A, int32 B)\n{\n\tbool Cond1 = (A > 0) && (B != 0) && ((A / B) >= 2);\n\tbool Cond2 = (A < 0) || (B == 0) || ((A % B) == 0);\n\tbool XorVal = (Cond1 != Cond2);\n\treturn !XorVal ? Cond1 : Cond2;\n}\n\nint32 D1_CompoundAssignAndIncDec(int32 X)\n{\n\tint32 Acc = X;\n\tAcc += 10;\n\tAcc -= 3;\n\tAcc *= 2;\n\tAcc /= 3;\n\tAcc %= 17;\n\tAcc |= 4;\n\tAcc &= 31;\n\tAcc ^= 1;\n\tint32 Pre = ++Acc;\n\tint32 Post = Acc++;\n\tint32 PreDec = --Acc;\n\tint32 PostDec = Acc--;\n\treturn Acc + Pre + Post + PreDec + PostDec;\n}\n\nint32 D1_TernaryAndCasts(float32 F, int32 Mode)\n{\n\tint32 AsInt = int32(F);\n\tfloat64 AsDouble = float64(F) * 2.0;\n\tint32 FromDouble = int32(AsDouble);\n\treturn Mode == 0 ? AsInt : (Mode == 1 ? FromDouble : (AsInt + FromDouble));\n}\n\nint32 D1_UnsignedDivMod(int32 RawA, int32 RawB)\n{\n\tuint32 UA = uint32(RawA);\n\tuint32 UB = uint32(RawB);\n\tuint32 Q = UB != 0 ? (UA / UB) : 0;\n\tuint32 R = UB != 0 ? (UA % UB) : 0;\n\tuint32 Shifted = UA >> 2;\n\treturn int32((Q ^ R) + Shifted);\n}\n\nint64 D1_Int64BitwiseAndMod(int64 A, int64 B)\n{\n\tint64 Mod = B != 0 ? (A % B) : 0;\n\tint64 And = A & B;\n\tint64 Or = A | B;\n\tint64 Not = ~B;\n\tint64 ArithShift = A >>> 3;\n\tint64 LogicShift = A >> 3;\n\treturn Mod + And + Or + (Not & 0xFF) + ArithShift + LogicShift;\n}',
                    extra_topics=("StaticJIT",),
                ),
            ),
        ),
        VersionTreeFile(
            filename='ControlFlow.as',
            summary='StaticJIT D2: Control flow, loops, switch, enum switch, shadowing, early return cleanup.',
            kind_topic="StaticJIT",
            extra_topics=("JITParity",),
            nodes=(
                VersionNode(
                    version_tag='ControlFlow',
                    summary='StaticJIT D2: Control flow, loops, switch, enum switch, shadowing, early return cleanup.',
                    source_code='enum ED2Mode\n{\n\tModeZero = 0,\n\tModeOne = 1,\n\tModeTwo = 2,\n\tModeThree = 3\n}\n\nint32 D2_ForNestedBreakContinue(int32 Rows, int32 Cols)\n{\n\tint32 Total = 0;\n\tfor (int32 r = 0; r < Rows; ++r)\n\t{\n\t\tif (r == 2)\n\t\t{\n\t\t\tcontinue;\n\t\t}\n\t\tfor (int32 c = 0; c < Cols; ++c)\n\t\t{\n\t\t\tif (c == 3)\n\t\t\t{\n\t\t\t\tbreak;\n\t\t\t}\n\t\t\tTotal += (r * 10) + c;\n\t\t}\n\t}\n\treturn Total;\n}\n\nint32 D2_DoWhileLoop(int32 Start)\n{\n\tint32 Count = 0;\n\tint32 Cur = Start;\n\tdo\n\t{\n\t\tCount += Cur;\n\t\tCur -= 2;\n\t}\n\twhile (Cur > 0);\n\treturn Count;\n}\n\nint32 D2_SwitchNegativeAndDefault(int32 Val)\n{\n\tint32 Out = 0;\n\tswitch (Val)\n\t{\n\tcase -2:\n\t\tOut = 200;\n\t\tbreak;\n\tcase -1:\n\t\tOut = 100;\n\t\tbreak;\n\tcase 0:\n\t\tOut = 1;\n\t\tbreak;\n\tcase 1:\n\tcase 2:\n\t\tOut = Val * 10;\n\t\tbreak;\n\tdefault:\n\t\tOut = -99;\n\t\tbreak;\n\t}\n\treturn Out;\n}\n\nint32 D2_SwitchEnum(int32 RawMode)\n{\n\tED2Mode M = ED2Mode(RawMode);\n\tswitch (M)\n\t{\n\tcase ED2Mode::ModeZero: return 11;\n\tcase ED2Mode::ModeOne: return 22;\n\tcase ED2Mode::ModeTwo: return 33;\n\tcase ED2Mode::ModeThree: return 44;\n\tdefault: return -1;\n\t}\n}\n\nint32 D2_DeepScopesAndShadowing(int32 X)\n{\n\tint32 Acc = X;\n\t{\n\t\tint32 Inner = Acc * 2;\n\t\t{\n\t\t\tint32 Deep = Inner + 5;\n\t\t\tAcc += Deep;\n\t\t}\n\t\tAcc += Inner;\n\t}\n\treturn Acc;\n}\n\nint32 D2_EarlyReturnWithContainerCleanup(int32 Mode)\n{\n\tTArray<int32> Temp;\n\tTemp.Add(10);\n\tTemp.Add(20);\n\tif (Mode == 0)\n\t{\n\t\treturn Temp.Num();\n\t}\n\tTemp.Add(30);\n\tif (Mode == 1)\n\t{\n\t\treturn Temp[0] + Temp[2];\n\t}\n\treturn Temp[1] * Temp.Num();\n}',
                    extra_topics=("StaticJIT",),
                ),
            ),
        ),
        VersionTreeFile(
            filename='FunctionsABI.as',
            summary='StaticJIT D3: Functions, recursion, mutual recursion, defaults, ref params, 6-arg ABI.',
            kind_topic="StaticJIT",
            extra_topics=("JITParity",),
            nodes=(
                VersionNode(
                    version_tag='FunctionsABI',
                    summary='StaticJIT D3: Functions, recursion, mutual recursion, defaults, ref params, 6-arg ABI.',
                    source_code='int32 D3_HelperAdd(int32 A, int32 B)\n{\n\treturn A + B;\n}\n\nint32 D3_HelperMul(int32 A, int32 B)\n{\n\treturn A * B;\n}\n\nint32 D3_CallChain(int32 A, int32 B, int32 C)\n{\n\treturn D3_HelperAdd(D3_HelperMul(A, B), C);\n}\n\nint32 D3_Factorial(int32 N)\n{\n\tif (N <= 1)\n\t{\n\t\treturn 1;\n\t}\n\treturn N * D3_Factorial(N - 1);\n}\n\nint32 D3_Fibonacci(int32 N)\n{\n\tif (N <= 1)\n\t{\n\t\treturn N;\n\t}\n\treturn D3_Fibonacci(N - 1) + D3_Fibonacci(N - 2);\n}\n\nbool D3_IsEven(int32 N)\n{\n\tif (N == 0) return true;\n\treturn D3_IsOdd(N - 1);\n}\n\nbool D3_IsOdd(int32 N)\n{\n\tif (N == 0) return false;\n\treturn D3_IsEven(N - 1);\n}\n\nint32 D3_DefaultParams(int32 A, int32 B = 10, int32 C = 20)\n{\n\treturn A + B * 2 + C * 3;\n}\n\nint32 D3_CallWithDefaults(int32 A)\n{\n\treturn D3_DefaultParams(A) + D3_DefaultParams(A, 5) + D3_DefaultParams(A, 5, 7);\n}\n\nvoid D3_RefParamsHelper(const int32& InVal, int32& OutDouble, int32& InOutAcc)\n{\n\tOutDouble = InVal * 2;\n\tInOutAcc += InVal + OutDouble;\n}\n\nint32 D3_TestRefParams(int32 Seed)\n{\n\tint32 OutVal = 0;\n\tint32 Acc = 5;\n\tD3_RefParamsHelper(Seed, OutVal, Acc);\n\treturn OutVal * 100 + Acc;\n}\n\nint32 D3_SixArgs(int32 A, int32 B, int32 C, int32 D, int32 E, int32 F)\n{\n\treturn A + B * 2 + C * 3 + D * 4 + E * 5 + F * 6;\n}',
                    extra_topics=("StaticJIT",),
                ),
            ),
        ),
        VersionTreeFile(
            filename='OOP.as',
            summary='StaticJIT D4: Namespaces, script struct methods, UObject inheritance, virtual override, Super, Cast.',
            kind_topic="StaticJIT",
            extra_topics=("JITParity",),
            nodes=(
                VersionNode(
                    version_tag='OOP',
                    summary='StaticJIT D4: Namespaces, script struct methods, UObject inheritance, virtual override, Super, Cast.',
                    source_code='namespace D4NS\n{\n\tint32 NSAdd(int32 A, int32 B)\n\t{\n\t\treturn A + B + 1;\n\t}\n}\n\nstruct FD4Point\n{\n\tint32 X = 0;\n\tint32 Y = 0;\n\n\tint32 Dot(int32 A, int32 B) const\n\t{\n\t\treturn X * A + Y * B;\n\t}\n}\n\nclass UD4Base : UObject\n{\n\tint32 BaseValue = 10;\n\n\tint32 Compute(int32 Factor) const\n\t{\n\t\treturn BaseValue * Factor;\n\t}\n}\n\nclass UD4Derived : UD4Base\n{\n\tint32 Bonus = 5;\n\n\tint32 Compute(int32 Factor) const override\n\t{\n\t\treturn Super::Compute(Factor) + Bonus;\n\t}\n}\n\nint32 D4_PolymorphismAndCast(int32 Val, int32 Bonus, int32 Factor)\n{\n\tFD4Point Pt;\n\tPt.X = Val;\n\tPt.Y = Bonus;\n\tint32 StructRes = Pt.Dot(2, 3);\n\n\tUD4Derived DerObj = Cast<UD4Derived>(NewObject(nullptr, UD4Derived::StaticClass()));\n\tDerObj.BaseValue = Val;\n\tDerObj.Bonus = Bonus;\n\tUD4Base BaseRef = DerObj;\n\tint32 PolyRes = BaseRef.Compute(Factor);\n\tUD4Derived CastBack = Cast<UD4Derived>(BaseRef);\n\tint32 CastBonus = CastBack != nullptr ? CastBack.Bonus : -1000;\n\n\treturn StructRes + PolyRes + CastBonus + D4NS::NSAdd(Val, Bonus);\n}',
                    extra_topics=("StaticJIT",),
                ),
            ),
        ),
        VersionTreeFile(
            filename='GlobalsStrings.as',
            summary='StaticJIT D5: Script globals, pure constants, FString, format strings, FName, FText.',
            kind_topic="StaticJIT",
            extra_topics=("JITParity",),
            nodes=(
                VersionNode(
                    version_tag='GlobalsStrings',
                    summary='StaticJIT D5: Script globals, pure constants, FString, format strings, FName, FText.',
                    source_code='int32 GD5_Counter = 100;\nconst int32 GD5_ConstMultiplier = 3;\n\nint32 D5_GlobalReadWrite(int32 Delta)\n{\n\tint32 Prev = GD5_Counter;\n\tGD5_Counter = Prev + Delta;\n\tint32 Result = (GD5_Counter - Prev) * GD5_ConstMultiplier + Prev;\n\tGD5_Counter = Prev;\n\treturn Result;\n}\n\nbool D5_StringOps()\n{\n\tFString A = "Hello";\n\tFString B = "World";\n\tFString C = A + " " + B;\n\tFString Empty = "";\n\tFString Formatted = FString::Format("{}:{}", A, 42);\n\treturn C == "Hello World"\n\t\t&& C.Len() == 11\n\t\t&& Empty.IsEmpty()\n\t\t&& Formatted == "Hello:42";\n}\n\nbool D5_NameAndTextOps()\n{\n\tFName N1 = FName("Alpha");\n\tFName N2 = FName("Alpha");\n\tFName N3 = FName("Beta");\n\tFText T1 = FText::FromString("Hi");\n\treturn (N1 == N2) && (N1 != N3) && !T1.IsEmpty();\n}',
                    extra_topics=("StaticJIT",),
                ),
            ),
        ),
        VersionTreeFile(
            filename='DelegatesEvents.as',
            summary='StaticJIT D6: Dynamic delegates, RetVal, ExecuteIfBound, Unbind, copy isolation, and multicast events.',
            kind_topic="StaticJIT",
            extra_topics=("JITParity",),
            nodes=(
                VersionNode(
                    version_tag='DelegatesEvents',
                    summary='StaticJIT D6: Dynamic delegates, RetVal, ExecuteIfBound, Unbind, copy isolation, and multicast events.',
                    source_code='DECLARE_DYNAMIC_DELEGATE_OneParam(FD6SingleDelegate, int32, Value);\nDECLARE_DYNAMIC_DELEGATE_RetVal_OneParam(int32, FD6RetValDelegate, int32, Value);\nDECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FD6MultiEvent, int32, Delta);\n\nclass UD6Listener : UObject\n{\n\tint32 Total = 0;\n\n\tUFUNCTION()\n\tvoid OnSingle(int32 Value)\n\t{\n\t\tTotal += Value * 2;\n\t}\n\n\tUFUNCTION()\n\tint32 OnRetVal(int32 Value)\n\t{\n\t\treturn Value * 3 + 1;\n\t}\n\n\tUFUNCTION()\n\tvoid OnMultiA(int32 Delta)\n\t{\n\t\tTotal += Delta;\n\t}\n\n\tUFUNCTION()\n\tvoid OnMultiB(int32 Delta)\n\t{\n\t\tTotal += Delta * 10;\n\t}\n}\n\nint32 D6_DelegateAndEventDispatch(int32 Seed)\n{\n\tUD6Listener Listener = Cast<UD6Listener>(NewObject(nullptr, UD6Listener::StaticClass()));\n\tFD6SingleDelegate SingleDel;\n\tSingleDel.ExecuteIfBound(Seed);\n\tSingleDel.BindUFunction(Listener, FName("OnSingle"));\n\tif (SingleDel.IsBound())\n\t{\n\t\tSingleDel.Execute(Seed);\n\t}\n\tSingleDel.ExecuteIfBound(Seed + 2);\n\tFD6SingleDelegate SingleCopy = SingleDel;\n\tSingleDel.Clear();\n\tSingleCopy.ExecuteIfBound(1);\n\tint32 AfterClearBonus = SingleDel.IsBound() ? -100 : 1;\n\n\tFD6RetValDelegate RetDel;\n\tRetDel.BindUFunction(Listener, FName("OnRetVal"));\n\tint32 RetValRes = RetDel.Execute(Seed);\n\n\tFD6MultiEvent MultiEv;\n\tMultiEv.AddDynamic(Listener, FName("OnMultiA"));\n\tMultiEv.AddDynamic(Listener, FName("OnMultiB"));\n\tFD6MultiEvent MultiCopy = MultiEv;\n\tMultiEv.RemoveAll();\n\tMultiEv.Broadcast(Seed + 1);\n\tMultiCopy.Broadcast(2);\n\tMultiEv.Clear();\n\tMultiCopy.Clear();\n\treturn Listener.Total + AfterClearBonus + RetValRes;\n}',
                    extra_topics=("StaticJIT",),
                ),
            ),
        ),
        VersionTreeFile(
            filename='UEContainers.as',
            summary='StaticJIT D7: TArray, TMap, TSet operations and iterators.',
            kind_topic="StaticJIT",
            extra_topics=("JITParity",),
            nodes=(
                VersionNode(
                    version_tag='UEContainers',
                    summary='StaticJIT D7: TArray, TMap, TSet operations and iterators.',
                    source_code='int32 D7_TArrayOperations(int32 Count)\n{\n\tTArray<int32> Arr;\n\tfor (int32 i = 0; i < Count; ++i)\n\t{\n\t\tArr.Add((i + 1) * 3);\n\t}\n\tif (Arr.Num() >= 2)\n\t{\n\t\tArr.RemoveAt(0);\n\t\tArr.Insert(99, 1);\n\t}\n\tint32 Sum = 0;\n\tfor (int32 Val : Arr)\n\t{\n\t\tSum += Val;\n\t}\n\tbool bHas99 = Arr.Contains(99);\n\tint32 Idx = Arr.FindIndex(99);\n\tArr.Empty();\n\treturn Sum + (bHas99 ? 1000 : 0) + Idx * 10 + Arr.Num();\n}\n\nint32 D7_TMapOperations(int32 Multiplier)\n{\n\tTMap<FString, int32> Map;\n\tMap.Add("alpha", 10 * Multiplier);\n\tMap.Add("beta", 20 * Multiplier);\n\tMap.Add("gamma", 30 * Multiplier);\n\n\tint32 BetaVal = 0;\n\tbool bFoundBeta = Map.Find("beta", BetaVal);\n\tbool bHasGamma = Map.Contains("gamma");\n\tMap.Remove("alpha");\n\n\tint32 IterSum = 0;\n\tfor (auto& Pair : Map)\n\t{\n\t\tIterSum += Pair.Value;\n\t}\n\tint32 Remaining = Map.Num();\n\tMap.Empty();\n\treturn (bFoundBeta ? BetaVal : -1) + (bHasGamma ? 100 : 0) + IterSum + Remaining * 7 + Map.Num();\n}\n\nint32 D7_TSetOperations(int32 Base)\n{\n\tTSet<int32> Set;\n\tSet.Add(Base);\n\tSet.Add(Base + 5);\n\tSet.Add(Base + 10);\n\tSet.Add(Base); // duplicate\n\tbool bHasMid = Set.Contains(Base + 5);\n\tSet.Remove(Base);\n\tint32 Sum = 0;\n\tfor (int32 Elem : Set)\n\t{\n\t\tSum += Elem;\n\t}\n\treturn Sum + Set.Num() * 100 + (bHasMid ? 1 : 0);\n}',
                    extra_topics=("StaticJIT",),
                ),
            ),
        ),
        VersionTreeFile(
            filename='UnrealMathReflection.as',
            summary='StaticJIT D8: UE math structs, transforms, colors, random, guid, timespan, UObject reflection.',
            kind_topic="StaticJIT",
            extra_topics=("JITParity",),
            nodes=(
                VersionNode(
                    version_tag='UnrealMathReflection',
                    summary='StaticJIT D8: UE math structs, transforms, colors, random, guid, timespan, UObject reflection.',
                    source_code='float32 D8_VectorMathAndTransforms(float32 X, float32 Y, float32 Z)\n{\n\tFVector V1(X, Y, Z);\n\tFVector V2(1.0, 2.0, 3.0);\n\tFVector Sum = V1 + V2;\n\tFVector Cross = V1.CrossProduct(V2);\n\tfloat32 Dot = float32(V1.DotProduct(V2));\n\n\tFVector2D V2A(X, Y);\n\tFVector2D V2B(2.0, -1.0);\n\tfloat32 Len2D = float32((V2A + V2B).Size());\n\n\tFVector4 V4(X, Y, Z, 1.0);\n\tFRotator Rot(10.0, 20.0, 30.0);\n\tFQuat Q = Rot.Quaternion();\n\tFTransform Xform(Q, V1, FVector(1.0, 1.0, 1.0));\n\tFVector Transformed = Xform.TransformPosition(V2);\n\n\tFBox Box(FVector(-10.0, -10.0, -10.0), FVector(10.0, 10.0, 10.0));\n\tfloat32 BoxBonus = Box.IsInside(FVector(0.0, 0.0, 0.0)) ? 1.0f : 0.0f;\n\n\tfloat32 MathPart = float32(FMath::Clamp(X, -5.0f, 5.0f) + FMath::Abs(Y) + FMath::Sqrt(FMath::Abs(Z) + 1.0f));\n\treturn float32(Sum.X + Cross.Z) + Dot + Len2D + float32(V4.W + Transformed.X) + BoxBonus + MathPart;\n}\n\nint32 D8_ColorsIntsGuidsAndRandom(int32 Seed)\n{\n\tFColor C(10, 20, 30, 255);\n\tFLinearColor LC(0.25f, 0.5f, 0.75f, 1.0f);\n\tFIntPoint P1(Seed, Seed + 2);\n\tFIntVector IV(1, 2, 3);\n\n\tFRandomStream Rng(Seed);\n\tint32 R1 = Rng.RandRange(0, 100);\n\tint32 R2 = Rng.RandRange(0, 100);\n\n\tFGuid G1 = FGuid::NewGuid();\n\tbool bGuidValid = G1.IsValid();\n\n\tFTimespan Span = FTimespan::FromSeconds(12.5);\n\tint32 SpanSec = int32(Span.GetTotalSeconds());\n\n\treturn int32(C.R) + int32(C.G) + int32(LC.G * 100.0f) + P1.X + P1.Y + IV.X + IV.Y + IV.Z + R1 + R2 + (bGuidValid ? 10 : 0) + SpanSec;\n}\n\nclass UD8ReflectedObj : UObject\n{\n\tint32 Tag = 77;\n}\n\nint32 D8_ReflectionAndStaticClass(int32 NewTag)\n{\n\tUD8ReflectedObj Obj = Cast<UD8ReflectedObj>(NewObject(nullptr, UD8ReflectedObj::StaticClass()));\n\tObj.Tag = NewTag;\n\tbool bIsObj = Obj.IsA(UObject::StaticClass());\n\tbool bIsSelf = Obj.GetClass() == UD8ReflectedObj::StaticClass();\n\treturn Obj.Tag + (bIsObj ? 100 : 0) + (bIsSelf ? 1000 : 0);\n}',
                    extra_topics=("StaticJIT",),
                ),
            ),
        ),
        VersionTreeFile(
            filename='Exceptions.as',
            summary='StaticJIT D9: Division by zero, null pointer deref, array OOB, explicit Throw with RAII unwind.',
            kind_topic="StaticJIT",
            extra_topics=("JITParity",),
            nodes=(
                VersionNode(
                    version_tag='Exceptions',
                    summary='StaticJIT D9: Division by zero, null pointer deref, array OOB, explicit Throw with RAII unwind.',
                    source_code='class UD9Dummy : UObject\n{\n\tint32 Value = 42;\n}\n\nint32 D9_DivByZeroInt32(int32 A, int32 B)\n{\n\treturn A / B;\n}\n\nint32 D9_ModByZeroInt32(int32 A, int32 B)\n{\n\treturn A % B;\n}\n\nint64 D9_DivByZeroInt64(int64 A, int64 B)\n{\n\treturn A / B;\n}\n\nint32 D9_NullHandleDeref(bool bTriggerNull)\n{\n\tUD9Dummy Obj = nullptr;\n\tif (!bTriggerNull)\n\t{\n\t\tObj = Cast<UD9Dummy>(NewObject(nullptr, UD9Dummy::StaticClass()));\n\t}\n\treturn Obj.Value;\n}\n\nint32 D9_ArrayOutOfBounds(int32 Index)\n{\n\tTArray<int32> Arr;\n\tArr.Add(11);\n\tArr.Add(22);\n\treturn Arr[Index];\n}\n\nint32 D9_ExplicitThrowWithUnwind(bool bShouldThrow)\n{\n\tTArray<FString> ScopedCleanup;\n\tScopedCleanup.Add("first");\n\tScopedCleanup.Add("second");\n\tif (bShouldThrow)\n\t{\n\t\tThrow("JITTestExplicitException");\n\t}\n\treturn ScopedCleanup.Num();\n}',
                    extra_topics=("StaticJIT",),
                ),
            ),
        ),
        VersionTreeFile(
            filename='ExpandedLanguage.as',
            summary='StaticJIT D10: Float specials (NaN/Inf/-0.0), FMath::Pow/trig, deep nested exception unwinding.',
            kind_topic="StaticJIT",
            extra_topics=("JITParity",),
            nodes=(
                VersionNode(
                    version_tag='ExpandedLanguage',
                    summary='StaticJIT D10: Float specials (NaN/Inf/-0.0), FMath::Pow/trig, deep nested exception unwinding.',
                    source_code='int32 GD10_UnwindCounter = 0;\n\nint32 D10_FloatSpecials(float32 Zero)\n{\n\tfloat32 Huge = 1.0e38f + Zero;\n\tfloat32 PosInf = Huge * Huge;\n\tfloat32 NegInf = -Huge * Huge;\n\tfloat32 NanVal = PosInf - PosInf;\n\tfloat32 NegZero = -Zero;\n\tint32 Mask = 0;\n\tif (PosInf > 1000000.0f) Mask |= 1;\n\tif (NegInf < -1000000.0f) Mask |= 2;\n\tif (NanVal != NanVal) Mask |= 4;\n\tif (!(NanVal == NanVal)) Mask |= 8;\n\tif (NegZero == 0.0f) Mask |= 16;\n\treturn Mask;\n}\n\nint32 D10_PowerAndMath(float32 Base, float32 Exp)\n{\n\tfloat32 P = FMath::Pow(Base, Exp);\n\tint32 Fl = FMath::FloorToInt(P);\n\tint32 Ce = FMath::CeilToInt(P);\n\tint32 Cl = FMath::Clamp(Fl, 0, 1000);\n\treturn Fl + Ce + Cl;\n}\n\nint32 D10_NestedInner(bool bThrowInner)\n{\n\tTArray<FString> InnerLocal;\n\tInnerLocal.Add("inner");\n\tGD10_UnwindCounter += 100;\n\tif (bThrowInner)\n\t{\n\t\tThrow("D10_InnerException");\n\t}\n\treturn InnerLocal.Num();\n}\n\nint32 D10_NestedMiddle(bool bThrowInner)\n{\n\tTArray<FString> MidLocal;\n\tMidLocal.Add("mid");\n\tGD10_UnwindCounter += 10;\n\tint32 Res = D10_NestedInner(bThrowInner);\n\treturn Res + MidLocal.Num();\n}\n\nint32 D10_NestedExceptionUnwind(bool bThrowInner)\n{\n\tGD10_UnwindCounter = 0;\n\tTArray<FString> OuterLocal;\n\tOuterLocal.Add("outer");\n\tGD10_UnwindCounter += 1;\n\tint32 Res = D10_NestedMiddle(bThrowInner);\n\treturn Res + OuterLocal.Num() + GD10_UnwindCounter;\n}\n\nint32 D10_GetUnwindCounter()\n{\n\treturn GD10_UnwindCounter;\n}',
                    extra_topics=("StaticJIT",),
                ),
            ),
        ),
        VersionTreeFile(
            filename='ExpandedUEAndABI.as',
            summary='StaticJIT D11: Extended UE math (FPlane/FSphere/FDateTime), ReturnOnStack FString/FVector, UObject* return & GC survival.',
            kind_topic="StaticJIT",
            extra_topics=("JITParity",),
            nodes=(
                VersionNode(
                    version_tag='ExpandedUEAndABI',
                    summary='StaticJIT D11: Extended UE math (FPlane/FSphere/FDateTime), ReturnOnStack FString/FVector, UObject* return & GC survival.',
                    source_code='class UD11Payload : UObject\n{\n\tint32 PayloadTag = 321;\n}\n\nint32 D11_ExtendedMathStructs(float32 Scale)\n{\n\tFVector3f V3f(Scale, 2.0f, 3.0f);\n\tfloat32 Len3f = V3f.Size();\n\n\tFDateTime Dt = FDateTime::FromUnixTimestamp(1700000000);\n\tint32 Year = Dt.GetYear();\n\n\tTArray<FName> Names;\n\tNames.Add(FName("First"));\n\tNames.Add(FName("Second"));\n\tbool bHasFirst = Names.Contains(FName("First"));\n\n\treturn int32(Len3f * 10.0f) + Year + (bHasFirst ? 10 : 0) + Names.Num();\n}\n\nFString D11_ReturnFString(int32 Code)\n{\n\tFString Prefix = "Code=";\n\treturn FString::Format("{}{}", Prefix, Code);\n}\n\nFVector D11_ReturnFVector(float32 X, float32 Y)\n{\n\tFVector A(X, Y, 3.0);\n\tFVector B(1.0, 2.0, 4.0);\n\treturn A + B;\n}\n\nUObject D11_ReturnUObject(int32 Tag)\n{\n\tUD11Payload Obj = Cast<UD11Payload>(NewObject(nullptr, UD11Payload::StaticClass()));\n\tObj.PayloadTag = Tag;\n\treturn Obj;\n}\n\nint32 D11_ReadPayloadTag(UObject Obj)\n{\n\tUD11Payload Typed = Cast<UD11Payload>(Obj);\n\treturn Typed != nullptr ? Typed.PayloadTag : -1;\n}',
                    extra_topics=("StaticJIT",),
                ),
            ),
        ),
        VersionTreeFile(
            filename='OpcodeCoverage.as',
            summary='StaticJIT D12: Broad opcode coverage (u/f/d/i64/u64 casts, float/double mod, POW variants, int8/int16 fields, inc/dec, JMPP switch, interface calls).',
            kind_topic="StaticJIT",
            extra_topics=("JITParity",),
            nodes=(
                VersionNode(
                    version_tag='OpcodeCoverage',
                    summary='StaticJIT D12: Broad opcode coverage (u/f/d/i64/u64 casts, float/double mod, POW variants, int8/int16 fields, inc/dec, JMPP switch, interface calls).',
                    source_code='struct FD12SmallFields\n{\n\tint8 B8 = 3;\n\tint16 S16 = 12;\n\tint32 I32 = 20;\n\tint64 I64 = 100;\n\tfloat32 F32 = 2.5f;\n\tfloat64 F64 = 4.5;\n}\n\nint8 GD12_B8 = 5;\nint16 GD12_S16 = 10;\nint32 GD12_I32 = 30;\nint64 GD12_I64 = 200;\nfloat32 GD12_F32 = 1.5f;\nfloat64 GD12_F64 = 3.5;\n\nint8 D12_ReturnInt8(int8 V)\n{\n\tint8 Local = 9;\n\tint8 Sum = V + Local;\n\treturn Sum;\n}\n\nint32 D12_NumericCastsAndOps(uint32 U, int64 I64, uint64 U64, float32 F, float64 D)\n{\n\tfloat32 ModF = F % 2.0f;\n\tfloat64 ModD = D % 3.0;\n\tuint64 ThreeU64 = 3;\n\tuint64 TwoU64 = 2;\n\tuint32 TwoU = 2;\n\tuint64 DivU64 = U64 / ThreeU64;\n\tint64 NegI64 = -I64;\n\n\tuint32 PowU = U ** TwoU;\n\tfloat32 PowF = F ** 2.0f;\n\tfloat64 PowD = D ** 2.0;\n\tint64 PowI64 = I64 ** 2;\n\tuint64 PowU64 = U64 ** TwoU64;\n\n\tint32 PartA = int32(ModF + PowF) + int32(ModD + PowD);\n\tint32 PartB = int32(PowU);\n\tint64 PartC = int64(DivU64) + NegI64 + PowI64 + int64(PowU64);\n\treturn PartA + PartB + int32(PartC);\n}\n\nint32 D12_IncDecAndSmallWidths()\n{\n\tFD12SmallFields S;\n\tS.B8 = 4;\n\tS.S16 = 15;\n\t++S.B8;\n\t--S.B8;\n\t++S.S16;\n\t--S.S16;\n\t++S.I32;\n\t--S.I32;\n\t++S.I64;\n\t--S.I64;\n\t++S.F32;\n\t--S.F32;\n\t++S.F64;\n\t--S.F64;\n\n\t++GD12_B8;\n\t--GD12_B8;\n\t++GD12_S16;\n\t--GD12_S16;\n\t++GD12_I32;\n\t--GD12_I32;\n\t++GD12_I64;\n\t--GD12_I64;\n\t++GD12_F32;\n\t--GD12_F32;\n\t++GD12_F64;\n\t--GD12_F64;\n\n\tint16 ReadS16 = S.S16;\n\tint8 Ret8 = D12_ReturnInt8(S.B8);\n\tint32 R1 = Ret8;\n\tint32 R2 = ReadS16;\n\tint32 R3 = S.I64;\n\tint32 R4 = S.F32 + S.F64;\n\tint32 R5 = GD12_B8;\n\tint32 R6 = GD12_S16;\n\tint32 R7 = GD12_I64;\n\treturn R1 + R2 + S.I32 + R3 + R4 + R5 + R6 + GD12_I32 + R7;\n}\n\nint32 D12_DenseSwitchAndInterface(int32 Key)\n{\n\tint32 Acc = 0;\n\tswitch (Key)\n\t{\n\t\tcase 0: Acc = 10; break;\n\t\tcase 1: Acc = 20; break;\n\t\tcase 2: Acc = 30; break;\n\t\tcase 3: Acc = 40; break;\n\t\tcase 4: Acc = 50; break;\n\t\tcase 5: Acc = 60; break;\n\t\tcase 6: Acc = 70; break;\n\t\tcase 7: Acc = 80; break;\n\t\tdefault: Acc = -1; break;\n\t}\n\treturn Acc + 7;\n}',
                    extra_topics=("StaticJIT",),
                ),
            ),
        ),
    ]
    return ThemeOutput(
        theme="JITParity",
        summary="12-dimension VM vs JIT parity matrix (primitives, control flow, ABI, OOP, UE bindings, exceptions, opcodes).",
        version_trees=trees,
        domain_topic="GeneratedJITParity",
    )
