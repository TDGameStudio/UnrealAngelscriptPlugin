/**
 * @summary Class handle locals, member reads, and nullptr then construct.
 * @topic Language, Class, JIT
 */

/**
 * @begin handle-local
 * @summary A local handle produced by Cast<> can read the same field.
 * @topic RuntimeTest, Deferred
 */
class AHolder
{
	int Value;
}

int UseLocal()
{
	AHolder Object;
	Object.Value = 3;
	AHolder@ Local = Object;
	AHolder@ Again = Cast<AHolder>(Local);
	return Again.Value;
}
/** @end */

/**
 * @begin handle-member-read
 * @summary A handle parameter can read a member.
 * @topic CoreTest
 */
class AHolder
{
	int Value;
}

int ReadMember(AHolder@ Object)
{
	return Object.Value;
}

int UseMemberRead()
{
	AHolder Object;
	Object.Value = 5;
	return ReadMember(Object);
}
/** @end */

/**
 * @begin handle-null-then-construct
 * @summary A handle starts as nullptr and then refers to a constructed instance.
 * @topic CoreTest
 */
class AHolder
{
	int Value;
}

int UseNullThenConstruct()
{
	AHolder@ Object = nullptr;
	AHolder Fresh;
	Fresh.Value = 4;
	Object = Fresh;
	return Object.Value;
}
/** @end */
