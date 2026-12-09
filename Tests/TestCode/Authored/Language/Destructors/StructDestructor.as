/**
 * @summary Struct-declared destructors that match the enclosing type name.
 * @topic Language, Destructors, CoreHost, Positive, JIT
 */

/**
 * @begin struct-destructor
 * @summary A struct may declare an empty destructor.
 */
struct FPoint
{
	int X;

	~FPoint()
	{
	}
}

int UseStruct()
{
	FPoint Value;
	Value.X = 8;
	return Value.X;
}
/** @end */

/**
 * @begin struct-destructor-reads-field
 * @summary A struct destructor may read a field.
 */
struct FPoint
{
	int X;

	~FPoint()
	{
		int Local = X;
	}
}

int UseStruct()
{
	FPoint Value;
	Value.X = 8;
	return Value.X;
}
/** @end */
