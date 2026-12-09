/**
 * @summary A derived handle can be viewed as its base handle.
 * @topic Language, Inheritance, CoreHost, Positive, JIT
 */

/**
 * @begin derived-handle-as-base
 * @summary Assigning a derived handle to a base handle exposes base fields.
 */
class ABase
{
	int Value;
}

class AChild : ABase
{
	int Extra;
}

int UseHandle(AChild@ Child)
{
	ABase@ Parent = Child;
	return Parent.Value;
}
/** @end */
