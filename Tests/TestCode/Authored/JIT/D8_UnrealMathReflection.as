/**
 * @version v1
 * @summary StaticJIT D8: UE math structs, transforms, colors, random, guid, timespan, UObject reflection.
 * @topic StaticJIT
 *
 * D8_UnrealMathReflection // StaticJIT D8: UE math structs, transforms, colors, random, guid, timespan, UObject reflection.
 */
/**
 * @begin D8_UnrealMathReflection
 * @summary StaticJIT D8: UE math structs, transforms, colors, random, guid, timespan, UObject reflection.
 * @topic StaticJIT
 */
float32 D8_VectorMathAndTransforms(float32 X, float32 Y, float32 Z)
{
	FVector V1(X, Y, Z);
	FVector V2(1.0, 2.0, 3.0);
	FVector Sum = V1 + V2;
	FVector Cross = V1.CrossProduct(V2);
	float32 Dot = float32(V1.DotProduct(V2));

	FVector2D V2A(X, Y);
	FVector2D V2B(2.0, -1.0);
	float32 Len2D = float32((V2A + V2B).Size());

	FVector4 V4(X, Y, Z, 1.0);
	FRotator Rot(10.0, 20.0, 30.0);
	FQuat Q = Rot.Quaternion();
	FTransform Xform(Q, V1, FVector(1.0, 1.0, 1.0));
	FVector Transformed = Xform.TransformPosition(V2);

	FBox Box(FVector(-10.0, -10.0, -10.0), FVector(10.0, 10.0, 10.0));
	float32 BoxBonus = Box.IsInside(FVector(0.0, 0.0, 0.0)) ? 1.0f : 0.0f;

	float32 MathPart = float32(Math::Clamp(X, -5.0f, 5.0f) + Math::Abs(Y) + Math::Sqrt(Math::Abs(Z) + 1.0f));
	return float32(Sum.X + Cross.Z) + Dot + Len2D + float32(V4.W + Transformed.X) + BoxBonus + MathPart;
}

int32 D8_ColorsIntsGuidsAndRandom(int32 Seed)
{
	FColor C(10, 20, 30, 255);
	FLinearColor LC(0.25f, 0.5f, 0.75f, 1.0f);
	FIntPoint P1(Seed, Seed + 2);
	FIntVector IV(1, 2, 3);

	FRandomStream Rng(Seed);
	int32 R1 = Rng.RandRange(0, 100);
	int32 R2 = Rng.RandRange(0, 100);

	FGuid G1 = FGuid::NewGuid();
	bool bGuidValid = G1.IsValid();

	FTimespan Span = FTimespan::FromSeconds(12.5);
	int32 SpanSec = int32(Span.GetTotalSeconds());

	return int32(C.R) + int32(C.G) + int32(LC.G * 100.0f) + P1.X + P1.Y + IV.X + IV.Y + IV.Z + R1 + R2 + (bGuidValid ? 10 : 0) + SpanSec;
}

class UD8ReflectedObj : UObject
{
	int32 Tag = 77;
}

int32 D8_ReflectionAndStaticClass(int32 NewTag)
{
	UD8ReflectedObj Obj = Cast<UD8ReflectedObj>(NewObject(nullptr, UD8ReflectedObj::StaticClass()));
	Obj.Tag = NewTag;
	bool bIsObj = Obj.IsA(UObject::StaticClass());
	bool bIsSelf = Obj.GetClass() == UD8ReflectedObj::StaticClass();
	return Obj.Tag + (bIsObj ? 100 : 0) + (bIsSelf ? 1000 : 0);
}
/** @end */
