/**
 * @summary Reference parameters and reference locals.
 * @topic Language, Syntax, CoreHost, Positive, JIT
 */

/**
 * @begin references
 * @summary In, out, and inout references plus a local alias.
 */
void WriteRef(int& Value)
{
	Value = 5;
}

void AdjustRef(int& Value)
{
	Value += 2;
}

int ReadRef(const int& Value)
{
	return Value;
}

int UseReferences()
{
	int Value = 0;
	WriteRef(Value);
	AdjustRef(Value);
	int& Alias = Value;
	Alias += 1;
	return ReadRef(Value);
}
/** @end */

/**
 * @begin function-reference-parameter-combinations
 * @summary Positive language form retained from legacy function reference parameter combinations.
 */
void DefaultAndOut(int& Result, int Value = 10)
	{
		Result = Value * 2;
	}

	void DefaultAndOutUsingDefault(int& Result)
	{
		DefaultAndOut(Result);
	}

	void MultipleOutOrder(int Seed, int& A, int& B, int& C)
	{
		A = Seed + 1;
		B = Seed + 2;
		C = Seed + 3;
	}

	void PreserveInOut(int& Value)
	{
		int Original = Value;
		Value = Original * 2 + 1;
	}

	int ConstInValue(const int& Value)
	{
		return Value + 1;
	}
/** @end */

/**
 * @begin ref-to-local
 * @summary A reference parameter writes through a local.
 */
void Write(int& Amount)
{
	Amount = 9;
}

int UseRef()
{
	int Value = 0;
	Write(Value);
	return Value;
}
/** @end */

/**
 * @begin ref-inout-chain
 * @summary Two inout references update the same local in sequence.
 */
void AddOne(int& Amount)
{
	Amount += 1;
}

void AddTwo(int& Amount)
{
	Amount += 2;
}

int UseChain()
{
	int Value = 0;
	AddOne(Value);
	AddTwo(Value);
	return Value;
}
/** @end */

/**
 * @begin ref-out-parameter
 * @summary An & parameter writes back into the caller's local.
 */
void Write(int& Result)
{
	Result = 7;
}

int UseOut()
{
	int Value = 0;
	Write(Value);
	return Value;
}
/** @end */

/**
 * @begin ref-to-member
 * @summary A local reference aliases a struct member.
 */
struct FHolder
{
	int Value;
}

int ReadMember()
{
	FHolder Holder;
	Holder.Value = 3;
	int& Alias = Holder.Value;
	return Alias;
}
/** @end */
