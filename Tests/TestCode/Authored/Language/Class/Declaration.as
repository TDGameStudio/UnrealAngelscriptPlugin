/**
 * @summary Empty class declaration forms.
 * @topic Language, Class, CoreHost, Positive, JIT
 */

/**
 * @begin empty-body
 * @summary An empty class can still be constructed.
 */
class AEmpty
{
}

int UseEmpty()
{
	AEmpty Object;
	return 0;
}
/** @end */

/**
 * @begin empty-class-as-parameter
 * @summary An empty class can be passed by value.
 */
class AEmpty
{
}

int Accept(AEmpty Object)
{
	return 0;
}

int UseParam()
{
	AEmpty Object;
	return Accept(Object);
}
/** @end */
