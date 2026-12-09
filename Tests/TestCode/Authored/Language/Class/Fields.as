/**
 * @summary Class field assignment and in-class initializers.
 * @topic Language, Class, CoreHost, Positive, JIT
 */

/**
 * @begin field-assign
 * @summary Object.Value = 5 is read back as 5.
 */
class AHolder
{
	int Value;
}

int AssignThenRead()
{
	AHolder Object;
	Object.Value = 5;
	return Object.Value;
}
/** @end */

/**
 * @begin field-compound-assign
 * @summary A field accepts += after a first write.
 */
class AHolder
{
	int Value;
}

int Compound()
{
	AHolder Object;
	Object.Value = 2;
	Object.Value += 7;
	return Object.Value;
}
/** @end */

/**
 * @begin field-initializer
 * @summary int Value = 3 is read back as 3 on a default-constructed instance.
 */
class AHolder
{
	int Value = 3;
}

int ReadDefault()
{
	AHolder Object;
	return Object.Value;
}
/** @end */

/**
 * @begin float-field-initializer
 * @summary A float field initializer is read back after default construction.
 */
class AScale
{
	float Amount = 2.5f;
}

float ReadAmount()
{
	AScale Object;
	return Object.Amount;
}
/** @end */

/**
 * @begin initializer-then-assign
 * @summary A later field write replaces the in-class initializer.
 */
class AHolder
{
	int Value = 3;
}

int Overwrite()
{
	AHolder Object;
	Object.Value = 9;
	return Object.Value;
}
/** @end */

/**
 * @begin two-int-fields
 * @summary Two integer fields can be written and read independently.
 */
class APoint
{
	int X;
	int Y;
}

int UseTwoFields()
{
	APoint Object;
	Object.X = 1;
	Object.Y = 2;
	return Object.X + Object.Y;
}
/** @end */

/**
 * @begin bool-field-initializer
 * @summary A bool field initializer is read back after default construction.
 */
class AFlag
{
	bool Ready = true;
}

bool ReadReady()
{
	AFlag Object;
	return Object.Ready;
}
/** @end */
