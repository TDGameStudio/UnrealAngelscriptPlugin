/**
 * @version v1
 * @summary StaticJIT D11: Extended UE math (FPlane/FSphere/FDateTime), ReturnOnStack FString/FVector, UObject* return & GC survival.
 * @topic StaticJIT
 *
 * D11_ExpandedUEAndABI // StaticJIT D11: Extended UE math (FPlane/FSphere/FDateTime), ReturnOnStack FString/FVector, UObject* return & GC survival.
 */
/**
 * @begin D11_ExpandedUEAndABI
 * @summary StaticJIT D11: Extended UE math (FPlane/FSphere/FDateTime), ReturnOnStack FString/FVector, UObject* return & GC survival.
 * @topic StaticJIT
 */
class UD11Payload : UObject
{
	int32 PayloadTag = 321;
}

int32 D11_ExtendedMathStructs(float32 Scale)
{
	FVector3f V3f(Scale, 2.0f, 3.0f);
	float32 Len3f = V3f.Size();

	FDateTime Dt = FDateTime::FromUnixTimestamp(1700000000);
	int32 Year = Dt.GetYear();

	TArray<FName> Names;
	Names.Add(n"First");
	Names.Add(n"Second");
	bool bHasFirst = Names.Contains(n"First");

	return int32(Len3f * 10.0f) + Year + (bHasFirst ? 10 : 0) + Names.Num();
}

FString D11_ReturnFString(int32 Code)
{
	FString Prefix = "Code=";
	return f"{Prefix}{Code}";
}

FVector D11_ReturnFVector(float32 X, float32 Y)
{
	FVector A(X, Y, 3.0);
	FVector B(1.0, 2.0, 4.0);
	return A + B;
}

UObject D11_ReturnUObject(int32 Tag)
{
	UD11Payload Obj = Cast<UD11Payload>(NewObject(nullptr, UD11Payload::StaticClass()));
	Obj.PayloadTag = Tag;
	return Obj;
}

int32 D11_ReadPayloadTag(UObject Obj)
{
	UD11Payload Typed = Cast<UD11Payload>(Obj);
	return Typed != nullptr ? Typed.PayloadTag : -1;
}
/** @end */
