/**
 * @summary Upcast, downcast, and round-trip class handle casts.
 * @topic Language, Casting, JIT
 */

/**
 * @begin implicit-derived-to-base
 * @summary Implicit derived handle converts to base.
 * @topic CoreTest
 */
class ABase
{
	int Id;
}

class ADerived : ABase
{
	int Extra;
}

ABase@ ImplicitDerivedToBase(ADerived@ Child)
{
	ABase@ Parent = Child;
	return Parent;
}
/** @end */

/**
 * @begin cast-to-parent
 * @summary Explicit Cast to the parent class.
 * @topic RuntimeTest
 */
class ABase
{
	int Id;
}

class ADerived : ABase
{
	int Extra;
}

ABase@ CastToParent(ADerived@ Child)
{
	return Cast<ABase>(Child);
}
/** @end */

/**
 * @begin cast-downcast
 * @summary Explicit downcast from a base handle.
 * @topic RuntimeTest
 */
class ABase
{
	int Id;
}

class ADerived : ABase
{
	int Extra;
}

ADerived@ CastDowncast(ABase@ Parent)
{
	return Cast<ADerived>(Parent);
}
/** @end */

/**
 * @begin cast-downcast-null-guard
 * @parent cast-downcast
 * @summary Same downcast, then reject a nullptr result.
 * @topic RuntimeTest
 */
class ABase
{
	int Id;
}

class ADerived : ABase
{
	int Extra;
}

ADerived@ CastDowncast(ABase@ Parent)
{
	ADerived@ Child = Cast<ADerived>(Parent);
	if (Child == nullptr)
	{
		return nullptr;
	}
	return Child;
}
/** @end */

/**
 * @begin cast-round-trip
 * @summary Upcast then downcast, with a nullptr check.
 * @topic RuntimeTest
 */
class ABase
{
	int Id;
}

class ADerived : ABase
{
	int Extra;
}

ADerived@ CastRoundTrip(ADerived@ Child)
{
	ABase@ Parent = Child;
	ADerived@ Again = Cast<ADerived>(Parent);
	if (Again == nullptr)
	{
		return nullptr;
	}
	return Again;
}
/** @end */

/**
 * @begin cast-null-handle
 * @summary Cast a nullptr base handle to derived.
 * @topic RuntimeTest
 */
class ABase
{
	int Id;
}

class ADerived : ABase
{
	int Extra;
}

ADerived@ CastNullHandle()
{
	ABase@ Parent = nullptr;
	return Cast<ADerived>(Parent);
}
/** @end */

/**
 * @begin cast-same-type
 * @summary Cast a handle to its own class.
 * @topic RuntimeTest
 */
class ABase
{
	int Id;
}

class ADerived : ABase
{
	int Extra;
}

ADerived@ CastSameType(ADerived@ Child)
{
	return Cast<ADerived>(Child);
}
/** @end */
