/**
 * @summary Class-declared destructors that match the enclosing type name.
 * @topic Language, Destructors, CoreHost, Positive, JIT
 */

/**
 * @begin class-destructor
 * @summary A class may declare an empty destructor.
 */
class ANode
{
	int Value;

	~ANode()
	{
	}
}

int UseDeclared()
{
	ANode Object;
	Object.Value = 4;
	return Object.Value;
}
/** @end */

/**
 * @begin destructor-reads-field
 * @summary ~ANode reads Value into a local; the instance still returns 4 before it dies.
 */
class ANode
{
	int Value;

	~ANode()
	{
		int Local = Value;
	}
}

int UseDeclared()
{
	ANode Object;
	Object.Value = 4;
	return Object.Value;
}
/** @end */

/**
 * @begin destructor-reads-two-fields
 * @summary A destructor may read more than one field.
 */
class ANode
{
	int Left;
	int Right;

	~ANode()
	{
		int Total = Left + Right;
	}
}

int UseTwo()
{
	ANode Object;
	Object.Left = 1;
	Object.Right = 2;
	return Object.Left + Object.Right;
}
/** @end */
