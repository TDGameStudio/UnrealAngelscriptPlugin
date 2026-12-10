/**
 * @summary Compile-fail cases for Overload.
 * @topic Language, Operators, CoreTest, CompileFail
 */

/**
 * @begin invalid-unknown-operator
 * @summary An unknown operator name is not a valid overload.
 * @topic Negative, Deferred
 */
struct FBad
{
	int opUnknown(int Other) const
	{
		return Other;
	}
}
/** @end */

/**
 * @begin invalid-addition-without-op-add
 * @summary Compile-rejection form retained from legacy addition without op add.
 * @topic Negative
 */
struct FMyType
{
	int X = 0;
}

void Test()
{
	FMyType A;
	FMyType B;
	FMyType C = A + B;
}
/** @end */

/**
 * @begin invalid-addition-without-op-add-coverage
 * @summary Compile-rejection form retained from legacy addition without op add coverage.
 * @topic Negative
 */
struct FNoPlus
{
	int Value = 0;
}

void Test()
{
	FNoPlus A;
	FNoPlus B;
	FNoPlus C = A + B;
}
/** @end */

/**
 * @begin invalid-duplicate-op-add
 * @summary Compile-rejection form retained from legacy duplicate op add.
 * @topic Negative
 */
struct FVecDupAdd
{
	int X = 0;

	FVecDupAdd opAdd(const FVecDupAdd& Other) const
	{
		return FVecDupAdd();
	}

	FVecDupAdd opAdd(const FVecDupAdd& Other) const
	{
		return FVecDupAdd();
	}
}
/** @end */

/**
 * @begin invalid-duplicate-op-add-coverage
 * @summary Compile-rejection form retained from legacy duplicate op add coverage.
 * @topic Negative
 */
struct FDuplicateOp
{
	FDuplicateOp opAdd(const FDuplicateOp& Other) const
	{
		return FDuplicateOp();
	}

	FDuplicateOp opAdd(const FDuplicateOp& Other) const
	{
		return FDuplicateOp();
	}
}
/** @end */

/**
 * @begin invalid-global-operator-overload
 * @summary Compile-rejection form retained from legacy global operator overload.
 * @topic Negative, Deferred
 */
int opAdd(int A, int B)
{
	return A + B;
}
/** @end */

/**
 * @begin invalid-invalid-operator-name
 * @summary Compile-rejection form retained from legacy invalid operator name.
 * @topic Negative, Deferred
 */
struct FVecInvalid
{
	int X = 0;

	FVecInvalid opInvalid(const FVecInvalid& Other) const
	{
		return FVecInvalid();
	}
}
/** @end */

/**
 * @begin invalid-op-add-returns-void
 * @summary Compile-rejection form retained from legacy op add returns void.
 * @topic Negative, Deferred
 */
struct FVecAddVoid
{
	int X = 0;

	void opAdd(const FVecAddVoid& Other) const
	{
	}
}
/** @end */

/**
 * @begin invalid-op-add-without-parameter
 * @summary Compile-rejection form retained from legacy op add without parameter.
 * @topic Negative, Deferred
 */
struct FVecBadParams
{
	int X = 0;

	FVecBadParams opAdd() const
	{
		return FVecBadParams();
	}
}
/** @end */

/**
 * @begin invalid-op-cmp-non-int-return
 * @summary Compile-rejection form retained from legacy op cmp non int return.
 * @topic Negative, Deferred
 */
struct FValCmpWrongRet
{
	int Value = 0;

	float opCmp(const FValCmpWrongRet& Other) const
	{
		return 0.0f;
	}
}
/** @end */

/**
 * @begin invalid-op-equals-non-bool-return
 * @summary Compile-rejection form retained from legacy op equals non bool return.
 * @topic Negative, Deferred
 */
struct FVecEqWrongRet
{
	int X = 0;

	int opEquals(const FVecEqWrongRet& Other) const
	{
		return 0;
	}
}
/** @end */

/**
 * @begin invalid-op-index-returns-void
 * @summary Compile-rejection form retained from legacy op index returns void.
 * @topic Negative
 */
struct FContainerBadRet
{
	array<int> Data;

	void opIndex(int Index) const
	{
	}
}
/** @end */

/**
 * @begin invalid-op-neg-with-parameter
 * @summary Compile-rejection form retained from legacy op neg with parameter.
 * @topic Negative, Deferred
 */
struct FVecNegParam
{
	int X = 0;

	FVecNegParam opNeg(int Dummy) const
	{
		return FVecNegParam();
	}
}
/** @end */
