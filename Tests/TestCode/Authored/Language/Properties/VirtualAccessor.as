/**
 * @summary Virtual property get_/set_ accessors, const getters, getter-only, indexed, and handle properties.
 * @topic Language, Properties, JIT, RuntimeTest
 */

/**
 * @begin const-getter
 * @summary A const getter can be read from a const handle.
 * @topic Deferred
 */
class AHolder
{
	int Stored;

	int get_Value() const property
	{
		return Stored;
	}
}

int ReadConst(const AHolder@ Object)
{
	return Object.Value;
}
/** @end */

/**
 * @begin getter-only
 * @summary Constructor stores 7; Object.Value reads 7 through get_Value.
 * @topic Deferred
 */
class AHolder
{
	int Stored;

	AHolder()
	{
		Stored = 7;
	}

	int get_Value() property
	{
		return Stored;
	}
}

int ReadOnly()
{
	AHolder Object;
	return Object.Value;
}
/** @end */

/**
 * @begin getter-only-on-handle
 * @summary A getter-only property can be read through a handle.
 * @topic Deferred
 */
class AHolder
{
	int Stored;

	int get_Value() property
	{
		return Stored;
	}
}

int ReadHandle(AHolder@ Object)
{
	return Object.Value;
}
/** @end */

/**
 * @begin getter-only-from-field
 * @summary Writing the backing field is visible through the getter-only property.
 * @topic Deferred
 */
class AHolder
{
	int Stored;

	int get_Value() property
	{
		return Stored;
	}
}

int ReadAfterFieldWrite()
{
	AHolder Object;
	Object.Stored = 11;
	return Object.Value;
}
/** @end */

/**
 * @begin getter-only-write
 * @summary Reading a getter-only property is legal.
 * @topic Deferred
 */
class AHolder
{
	int Stored;

	int get_Value() property
	{
		return Stored;
	}
}

int ReadOnly()
{
	AHolder Object;
	return Object.Value;
}
/** @end */

/**
 * @begin indexed
 * @summary Object.Value[i] reads and writes indexed accessors.
 * @topic Deferred
 */
class ASlots
{
	int First;
	int Second;

	int get_Value(int Index) property
	{
		if (Index == 0)
		{
			return First;
		}
		return Second;
	}

	void set_Value(int Index, int InValue) property
	{
		if (Index == 0)
		{
			First = InValue;
		}
		else
		{
			Second = InValue;
		}
	}
}

int UseIndexed()
{
	ASlots Object;
	Object.Value[0] = 2;
	Object.Value[1] = 5;
	return Object.Value[0] + Object.Value[1];
}
/** @end */

/**
 * @begin indexed-overwrite
 * @summary A later indexed write replaces the value at that index.
 * @topic Deferred
 */
class ASlots
{
	int First;
	int Second;

	int get_Value(int Index) property
	{
		if (Index == 0)
		{
			return First;
		}
		return Second;
	}

	void set_Value(int Index, int InValue) property
	{
		if (Index == 0)
		{
			First = InValue;
		}
		else
		{
			Second = InValue;
		}
	}
}

int UseOverwrite()
{
	ASlots Object;
	Object.Value[0] = 2;
	Object.Value[0] = 8;
	return Object.Value[0];
}
/** @end */

/**
 * @begin property-handle
 * @summary Object.Value = 6 through a handle reads back 6.
 * @topic Deferred
 */
class AHolder
{
	int Stored;

	int get_Value() property
	{
		return Stored;
	}

	void set_Value(int InValue) property
	{
		Stored = InValue;
	}
}

int UseHandle(AHolder@ Object)
{
	Object.Value = 6;
	return Object.Value;
}
/** @end */

/**
 * @begin handle-property-overwrite
 * @summary A later handle write replaces the earlier property value.
 * @topic Deferred
 */
class AHolder
{
	int Stored;

	int get_Value() property
	{
		return Stored;
	}

	void set_Value(int InValue) property
	{
		Stored = InValue;
	}
}

int UseOverwrite(AHolder@ Object)
{
	Object.Value = 1;
	Object.Value = 9;
	return Object.Value;
}
/** @end */

/**
 * @begin setter-only-read
 * @summary Writing a setter-only property is legal.
 * @topic Deferred
 */
class AHolder
{
	int Stored;

	void set_Value(int InValue) property
	{
		Stored = InValue;
	}
}

void WriteOnly()
{
	AHolder Object;
	Object.Value = 1;
}
/** @end */

/**
 * @begin setter-wrong-type
 * @summary set_Value(int) stores 4; reading the backing field returns 4.
 * @topic Deferred
 */
class AHolder
{
	int Stored;

	void set_Value(int InValue) property
	{
		Stored = InValue;
	}
}

int WriteInt()
{
	AHolder Object;
	Object.Value = 4;
	return Object.Stored;
}
/** @end */

/**
 * @begin virtual-accessor
 * @summary Object.Value reads and writes through the accessors.
 * @topic Deferred
 */
class AHolder
{
	int Stored;

	int get_Value() property
	{
		return Stored;
	}

	void set_Value(int InValue) property
	{
		Stored = InValue;
	}
}

int UseProperty()
{
	AHolder Object;
	Object.Value = 6;
	return Object.Value;
}
/** @end */

/**
 * @begin compound-assignment
 * @summary A read-write property accepts compound assignment.
 * @topic Deferred
 */
class AHolder
{
	int Stored;

	int get_Value() property
	{
		return Stored;
	}

	void set_Value(int InValue) property
	{
		Stored = InValue;
	}
}

int UseCompound()
{
	AHolder Object;
	Object.Value = 10;
	Object.Value += 3;
	return Object.Value;
}
/** @end */

/**
 * @begin property-overwrite
 * @summary A later property write replaces the earlier stored value.
 * @topic Deferred
 */
class AHolder
{
	int Stored;

	int get_Value() property
	{
		return Stored;
	}

	void set_Value(int InValue) property
	{
		Stored = InValue;
	}
}

int UseOverwrite()
{
	AHolder Object;
	Object.Value = 2;
	Object.Value = 9;
	return Object.Value;
}
/** @end */
