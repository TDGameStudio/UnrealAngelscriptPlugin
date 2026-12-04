/**
 * @version v1
 * @summary StaticJIT D3: Functions, recursion, mutual recursion, defaults, ref params, 6-arg ABI.
 * @topic StaticJIT
 *
 * D3_FunctionsABI // StaticJIT D3: Functions, recursion, mutual recursion, defaults, ref params, 6-arg ABI.
 */
/**
 * @begin D3_FunctionsABI
 * @summary StaticJIT D3: Functions, recursion, mutual recursion, defaults, ref params, 6-arg ABI.
 * @topic StaticJIT
 */
int32 D3_HelperAdd(int32 A, int32 B)
{
	return A + B;
}

int32 D3_HelperMul(int32 A, int32 B)
{
	return A * B;
}

int32 D3_CallChain(int32 A, int32 B, int32 C)
{
	return D3_HelperAdd(D3_HelperMul(A, B), C);
}

int32 D3_Factorial(int32 N)
{
	if (N <= 1)
	{
		return 1;
	}
	return N * D3_Factorial(N - 1);
}

int32 D3_Fibonacci(int32 N)
{
	if (N <= 1)
	{
		return N;
	}
	return D3_Fibonacci(N - 1) + D3_Fibonacci(N - 2);
}

bool D3_IsEven(int32 N)
{
	if (N == 0) return true;
	return D3_IsOdd(N - 1);
}

bool D3_IsOdd(int32 N)
{
	if (N == 0) return false;
	return D3_IsEven(N - 1);
}

int32 D3_DefaultParams(int32 A, int32 B = 10, int32 C = 20)
{
	return A + B * 2 + C * 3;
}

int32 D3_CallWithDefaults(int32 A)
{
	return D3_DefaultParams(A) + D3_DefaultParams(A, 5) + D3_DefaultParams(A, 5, 7);
}

void D3_RefParamsHelper(const int32&in InVal, int32&out OutDouble, int32&inout InOutAcc)
{
	OutDouble = InVal * 2;
	InOutAcc += InVal + OutDouble;
}

int32 D3_TestRefParams(int32 Seed)
{
	int32 OutVal = 0;
	int32 Acc = 5;
	D3_RefParamsHelper(Seed, OutVal, Acc);
	return OutVal * 100 + Acc;
}

int32 D3_SixArgs(int32 A, int32 B, int32 C, int32 D, int32 E, int32 F)
{
	return A + B * 2 + C * 3 + D * 4 + E * 5 + F * 6;
}
/** @end */
