/**
 * @version v1
 * @summary StaticJIT D9: Division by zero, null pointer deref, array OOB, explicit Throw with RAII unwind.
 * @topic StaticJIT
 *
 * D9_Exceptions // StaticJIT D9: Division by zero, null pointer deref, array OOB, explicit Throw with RAII unwind.
 */
/**
 * @begin D9_Exceptions
 * @summary StaticJIT D9: Division by zero, null pointer deref, array OOB, explicit Throw with RAII unwind.
 * @topic StaticJIT
 */
class UD9Dummy : UObject
{
	int32 Value = 42;
}

int32 D9_DivByZeroInt32(int32 A, int32 B)
{
	return A / B;
}

int32 D9_ModByZeroInt32(int32 A, int32 B)
{
	return A % B;
}

int64 D9_DivByZeroInt64(int64 A, int64 B)
{
	return A / B;
}

int32 D9_NullHandleDeref(bool bTriggerNull)
{
	UD9Dummy Obj = nullptr;
	if (!bTriggerNull)
	{
		Obj = Cast<UD9Dummy>(NewObject(nullptr, UD9Dummy::StaticClass()));
	}
	return Obj.Value;
}

int32 D9_ArrayOutOfBounds(int32 Index)
{
	TArray<int32> Arr;
	Arr.Add(11);
	Arr.Add(22);
	return Arr[Index];
}

int32 D9_ExplicitThrowWithUnwind(bool bShouldThrow)
{
	TArray<FString> ScopedCleanup;
	ScopedCleanup.Add("first");
	ScopedCleanup.Add("second");
	if (bShouldThrow)
	{
		Throw("JITTestExplicitException");
	}
	return ScopedCleanup.Num();
}
/** @end */
