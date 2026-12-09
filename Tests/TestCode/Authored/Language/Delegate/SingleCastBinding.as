/**
 * @version v1
 * @summary Ordinary single-cast delegate binding, execution, copy semantics, and higher-order usage.
 * @topic Language
 * @topic Delegate
 *
 * single-cast-free-and-higher-order    // Bind free functions, rebind, copy, pass by const ref, and return delegate.
 */
/**
 * @begin single-cast-free-and-higher-order
 * @summary Bind free functions, rebind, copy, pass by const ref, and return delegate.
 * @topic Delegate
 */
DECLARE_DELEGATE(FSimpleAction);
DECLARE_DELEGATE_RetVal_OneParam(int, FIntTransform, int);

int GCounter = 0;

void BumpCounter() { GCounter += 1; }
int AddTen(int V) { return V + 10; }
int MulTwo(int V) { return V * 2; }

int ApplyTransform(const FIntTransform& Fn, int Input)
{
	return Fn.IsBound() ? Fn.Execute(Input) : -1;
}

FIntTransform MakeDefaultTransform()
{
	FIntTransform Out;
	Out.Bind(AddTen);
	return Out;
}

int ExerciseSingleCast()
{
	FSimpleAction Act;
	Act.ExecuteIfBound();
	Act.Bind(BumpCounter);
	Act.Execute();
	Act.Clear();

	FIntTransform T1 = MakeDefaultTransform();
	FIntTransform T2 = T1;
	T2.Bind(MulTwo);
	int A = ApplyTransform(T1, 5);
	int B = ApplyTransform(T2, 5);
	return A + B + GCounter;
}
/** @end */
