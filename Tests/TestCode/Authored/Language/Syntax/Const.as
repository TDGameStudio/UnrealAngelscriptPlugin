/**
 * @summary Const locals and a const method that only reads.
 * @topic Language, Syntax, CoreHost, Positive, JIT
 */

/**
 * @begin const
 * @summary A const local and a const method that only reads.
 */
struct FHolder
{
	int Value;

	int Read() const
	{
		return Value;
	}
}

int ConstLocal()
{
	const int Limit = 3;
	FHolder Holder;
	Holder.Value = Limit;
	return Holder.Read();
}
/** @end */

/**
 * @begin const-method-on-struct
 * @summary Positive language form retained from legacy const method on struct.
 */
struct FStructConst
	{
		int X = 0;

		int GetX() const
		{
			return X;
		}
	}
/** @end */

/**
 * @begin const-int-local
 * @summary A const int local cannot be rebound.
 */
int ReadInt()
{
	const int Limit = 3;
	return Limit;
}
/** @end */

/**
 * @begin const-float-local
 * @summary A const float local cannot be rebound.
 */
float ReadFloat()
{
	const float Scale = 1.5f;
	return Scale;
}
/** @end */

/**
 * @begin const-string-local
 * @summary A const string local cannot be rebound.
 */
string Read()
{
	const string Text = "fixed";
	return Text;
}
/** @end */
