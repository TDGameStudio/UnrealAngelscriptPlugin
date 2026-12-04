/**
 * @version v1
 * @summary StaticJIT D5: Script globals, pure constants, FString, format strings, FName, FText.
 * @topic StaticJIT
 *
 * D5_GlobalsStrings // StaticJIT D5: Script globals, pure constants, FString, format strings, FName, FText.
 */
/**
 * @begin D5_GlobalsStrings
 * @summary StaticJIT D5: Script globals, pure constants, FString, format strings, FName, FText.
 * @topic StaticJIT
 */
int32 GD5_Counter = 100;
const int32 GD5_ConstMultiplier = 3;

int32 D5_GlobalReadWrite(int32 Delta)
{
	int32 Prev = GD5_Counter;
	GD5_Counter = Prev + Delta;
	int32 Result = (GD5_Counter - Prev) * GD5_ConstMultiplier + Prev;
	GD5_Counter = Prev;
	return Result;
}

bool D5_StringOps()
{
	FString A = "Hello";
	FString B = "World";
	FString C = A + " " + B;
	FString Empty = "";
	FString Formatted = f"{A}:{42}";
	return C == "Hello World"
		&& C.Len() == 11
		&& Empty.IsEmpty()
		&& Formatted == "Hello:42";
}

bool D5_NameAndTextOps()
{
	FName N1 = n"Alpha";
	FName N2 = n"Alpha";
	FName N3 = n"Beta";
	FText T1 = FText::FromString("Hi");
	return (N1 == N2) && (N1 != N3) && !T1.IsEmpty();
}
/** @end */
