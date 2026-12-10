/**
 * @summary Method final is a live function modifier; class-level final is not.
 * @topic Language, Inheritance, JIT, RuntimeTest
 */

/**
 * @begin final-method
 * @summary A method marked final can be called on its declaring class.
 * @topic Deferred
 */
class ABase
{
	int Value() final
	{
		return 7;
	}
}

int UseFinal()
{
	ABase Object;
	return Object.Value();
}
/** @end */

/**
 * @begin override-final-method
 * @summary An override may itself be marked final.
 * @topic Deferred
 */
class ABase
{
	int Value()
	{
		return 1;
	}
}

class AChild : ABase
{
	int Value() override final
	{
		return 3;
	}
}

int UseOverrideFinal()
{
	AChild Object;
	return Object.Value();
}
/** @end */
