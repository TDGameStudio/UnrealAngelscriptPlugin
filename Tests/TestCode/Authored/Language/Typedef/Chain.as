/**
 * @summary Typedef aliases that name another alias.
 * @topic Language, Typedef, JIT
 */

/**
 * @begin typedef-chain
 * @summary typedef Count Total lets Total Value = 4 assign and return 4.
 * @topic CoreTest
 */
typedef int Count;
typedef Count Total;

int UseChain()
{
	Total Value = 4;
	return Value;
}
/** @end */

/**
 * @begin chain-as-parameter
 * @summary The second alias can be a parameter type.
 * @topic RuntimeTest
 */
typedef int Count;
typedef Count Total;

int Double(Total Amount)
{
	return Amount + Amount;
}

int UseParam()
{
	Total Value = 3;
	return Double(Value);
}
/** @end */
