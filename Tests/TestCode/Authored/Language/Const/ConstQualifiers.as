/**
 * @summary Const locals, const methods (including this access), and const value parameters.
 * @topic Language, Const, JIT
 */

/**
 * @begin const-local
 * @summary const int X = 3 is readable and returns 3.
 * @topic CoreTest
 */
int ReadConst()
{
	const int X = 3;
	return X;
}
/** @end */

/**
 * @begin const-in-expression
 * @summary A const local can be used in an arithmetic expression.
 * @topic CoreTest
 */
int Added()
{
	const int X = 3;
	return X + 1;
}
/** @end */

/**
 * @begin const-zero
 * @summary A const local may be initialized to zero.
 * @topic CoreTest
 */
int Zero()
{
	const int X = 0;
	return X;
}
/** @end */

/**
 * @begin const-method
 * @summary Get returns Score from a const method.
 * @topic RuntimeTest, Deferred
 */
class AHost
{
	int Score;

	int Get() const
	{
		return Score;
	}
}

int ReadScore()
{
	AHost Object;
	Object.Score = 4;
	return Object.Get();
}
/** @end */

/**
 * @begin const-method-zero
 * @summary A const method returns a default-zero field.
 * @topic RuntimeTest, Deferred
 */
class AHost
{
	int Score;

	int Get() const
	{
		return Score;
	}
}

int ReadZero()
{
	AHost Object;
	return Object.Get();
}
/** @end */

/**
 * @begin const-method-this
 * @summary A const method may read the field through this.
 * @topic RuntimeTest, Deferred
 */
class AHost
{
	int Score;

	int Get() const
	{
		return this.Score;
	}
}

int ReadThroughThis()
{
	AHost Object;
	Object.Score = 4;
	return Object.Get();
}
/** @end */

/**
 * @begin const-parameter
 * @summary Identity returns the const int parameter unchanged.
 * @topic CoreTest
 */
int Identity(const int Value)
{
	return Value;
}

int UseParam()
{
	return Identity(3);
}
/** @end */

/**
 * @begin const-param-zero
 * @summary A const parameter may be zero.
 * @topic CoreTest
 */
int Identity(const int Value)
{
	return Value;
}

int UseZero()
{
	return Identity(0);
}
/** @end */

/**
 * @begin const-param-in-expression
 * @summary A const parameter can be used in an arithmetic expression.
 * @topic CoreTest
 */
int PlusOne(const int Value)
{
	return Value + 1;
}

int UseAdded()
{
	return PlusOne(3);
}
/** @end */
