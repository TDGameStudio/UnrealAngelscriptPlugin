/**
 * @summary Compile-fail cases for virtual properties: non-const getter on const, write without setter, read without getter, setter type mismatch, and invalid indexed/handle access.
 * @topic Language, Properties, CoreHost, CompileFail
 */

/**
 * @begin invalid-nonconst-getter-on-const
 * @summary A non-const getter cannot be read from a const receiver.
 */
class AHolder
{
	int Stored;

	int get_Value() property
	{
		return Stored;
	}
}

int Test(const AHolder@ Object)
{
	return Object.Value;
}
/** @end */

/**
 * @begin invalid-write-without-setter
 * @summary Assigning a getter-only property is rejected.
 */
class AHolder
{
	int Stored;

	int get_Value() property
	{
		return Stored;
	}
}

void Test()
{
	AHolder Object;
	Object.Value = 1;
}
/** @end */

/**
 * @begin invalid-indexed-without-subscript
 * @summary An indexed property cannot be read as a scalar.
 */
class ASlots
{
	int First;

	int get_Value(int Index) property
	{
		return First;
	}

	void set_Value(int Index, int InValue) property
	{
		First = InValue;
	}
}

int Test()
{
	ASlots Object;
	return Object.Value;
}
/** @end */

/**
 * @begin invalid-unknown-property-on-handle
 * @summary A handle cannot write a property name with no get_ or set_ accessor.
 */
class AHolder
{
	int Stored;
}

void Test(AHolder@ Object)
{
	Object.Value = 1;
}
/** @end */

/**
 * @begin invalid-read-without-getter
 * @summary Reading a setter-only property is rejected.
 */
class AHolder
{
	int Stored;

	void set_Value(int InValue) property
	{
		Stored = InValue;
	}
}

int Test()
{
	AHolder Object;
	return Object.Value;
}
/** @end */

/**
 * @begin invalid-setter-string-for-int
 * @summary A string cannot be assigned to an int property setter.
 */
class AHolder
{
	int Stored;

	void set_Value(int InValue) property
	{
		Stored = InValue;
	}
}

void Test()
{
	AHolder Object;
	Object.Value = "nope";
}
/** @end */

/**
 * @begin invalid-setter-bool-for-int
 * @summary A bool cannot be assigned to an int property setter.
 */
class AHolder
{
	int Stored;

	void set_Value(int InValue) property
	{
		Stored = InValue;
	}
}

void Test()
{
	AHolder Object;
	Object.Value = true;
}
/** @end */
