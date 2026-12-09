/**
 * @summary Primitive locals, a module-level int, and width-specific declarators.
 * @topic Language, Syntax, CoreHost, Positive, JIT
 */

/**
 * @begin variables
 * @summary Typed locals, a reference alias, and an inner-block variable.
 */
int PrimitiveLocals()
{
	int Count = 1;
	float Scale = 2.0f;
	bool Flag = true;
	int Total = Count + int(Scale);
	if (Flag)
	{
		int Inner = 3;
		Total += Inner;
	}
	return Total;
}

int ReferenceLocal()
{
	int Value = 1;
	int& Alias = Value;
	Alias = 4;
	return Value;
}
/** @end */

/**
 * @begin global-int
 * @summary A module-level integer read from a function.
 */
int GlobalCount = 1;

int ReadGlobal()
{
	return GlobalCount;
}
/** @end */

/**
 * @begin multi-declarator-int
 * @summary One int declaration names two initialized locals.
 */
int MultiDeclarator()
{
	int Left = 1, Right = 2;
	return Left + Right;
}
/** @end */

/**
 * @begin int8-local
 * @summary A local declared with the live int8 keyword.
 */
int8 Narrow()
{
	int8 Value = 1;
	return Value;
}
/** @end */

/**
 * @begin uint16-local
 * @summary A local declared with the live uint16 keyword.
 */
uint16 WideUnsigned()
{
	uint16 Value = 1;
	return Value;
}
/** @end */

/**
 * @begin float64-local
 * @summary A local declared with the live float64 keyword.
 */
float64 WideFloat()
{
	float64 Value = 1.0;
	return Value;
}
/** @end */
