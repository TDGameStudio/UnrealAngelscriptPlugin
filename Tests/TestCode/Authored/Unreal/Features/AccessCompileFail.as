/**
 * @summary Migrated Features AccessCompileFail scenarios (15 cases).
 * @topic Unreal, Features, GameHost, CompileFail
 */

/**
 * @begin access-specifier-at-global-scope
 * @summary An access specifier at global scope is rejected. This file is the illegal program itself; do not move the declaration into a class, since the global specifier is the point.
 */
private int GlobalVar = 5;
/** @end */

/**
 * @begin invalid-access-specifier-keyword-internal
 * @summary An unrecognised access specifier keyword is rejected. This file is the illegal program itself; do not replace internal with private or protected, since the invalid keyword is the point.
 */
// An actor that uses the invalid specifier internal on a member.
class AActorBadKeyword : AActor
{
	internal int X = 0;
}
/** @end */

/**
 * @begin private-init-call-from-outside
 * @summary Calling a private Init method from outside the declaring class is rejected. This file is the illegal program itself; do not make Init public, since the outside call is the point.
 */
// An actor whose Init method is private.
class AActorPrivStatic : AActor
{
	// A private Init method that outsiders must not call.
	private void Init()
	{
	}
}

// Attempt to call the private Init method from a free function.
void Test()
{
	AActorPrivStatic A;
	A.Init();
}
/** @end */

/**
 * @begin private-member-read-from-outside
 * @summary Reading a private member from outside the declaring class is rejected. This file is the illegal program itself; do not make Secret public, since the outside read is the point.
 */
// An actor whose only member is private.
class AActorPrivRead : AActor
{
	private int Secret = 42;
}

// Attempt to read the private member from a free function.
void Test()
{
	AActorPrivRead A;
	int X = A.Secret;
}
/** @end */

/**
 * @begin private-member-read-from-sibling-class
 * @summary Reading a private member from a sibling class is rejected. Sharing a base does not grant access to a sibling's private field. This file is the illegal program itself; do not make X public, since the sibling read is the.
 */
// A shared base that grants no private access between siblings.
class ABase : AActor
{
}

// One sibling that holds a private field.
class ASiblingA : ABase
{
	private int X = 1;
}

// The other sibling, which tries to read the private field.
class ASiblingB : ABase
{
	// Attempt to read the sibling's private member.
	void Foo()
	{
		ASiblingA A;
		int Y = A.X;
	}
}
/** @end */

/**
 * @begin private-member-read-from-unrelated-class
 * @summary Reading a private member from an unrelated class is rejected. This file is the illegal program itself; do not make Secret public, since the unrelated read is the point.
 */
// An actor whose only member is private.
class AActorPrivViaUnrel : AActor
{
	private int Secret = 42;
}

// An unrelated actor that tries to read the private member.
class AOther : AActor
{
	// Attempt to read Secret from a type that does not declare it.
	void Foo()
	{
		AActorPrivViaUnrel A;
		int X = A.Secret;
	}
}
/** @end */

/**
 * @begin private-member-write-from-derived-class
 * @summary Writing a private base member from a derived class is rejected. This file is the illegal program itself; do not make Secret protected, since the derived write is the point.
 */
// A base actor whose only member is private.
class ABaseActorPrivDeriv : AActor
{
	private int Secret = 42;
}

// A derived actor that tries to write the private base member.
class ADerivedActorPriv : ABaseActorPrivDeriv
{
	// Attempt to assign the private base member.
	void Foo()
	{
		Secret = 10;
	}
}
/** @end */

/**
 * @begin private-member-write-from-outside
 * @summary Writing a private member from outside the declaring class is rejected. This file is the illegal program itself; do not make X public, since the outside write is the point.
 */
// An actor whose only member is private.
class AActorPrivWrite : AActor
{
	private int X = 0;
}

// Attempt to write the private member from a free function.
void Test()
{
	AActorPrivWrite A;
	A.X = 5;
}
/** @end */

/**
 * @begin private-method-call-from-outside
 * @summary Calling a private method from outside the declaring class is rejected. This file is the illegal program itself; do not make SecretMethod public, since the outside call is the point.
 */
// An actor whose only method is private.
class AActorPrivMethod : AActor
{
	// A private method that outsiders must not call.
	private void SecretMethod()
	{
	}
}

// Attempt to call the private method from a free function.
void Test()
{
	AActorPrivMethod A;
	A.SecretMethod();
}
/** @end */

/**
 * @begin protected-member-read-from-outside
 * @summary Reading a protected member from a free function is rejected. This file is the illegal program itself; do not make ProtVal public, since the outside read is the point.
 */
// An actor whose only member is protected.
class AActorProtOut : AActor
{
	protected int ProtVal = 10;
}

// Attempt to read the protected member from a free function.
void Test()
{
	AActorProtOut A;
	int X = A.ProtVal;
}
/** @end */

/**
 * @begin protected-member-read-from-unrelated-class
 * @summary Reading a protected member from an unrelated class is rejected. This file is the illegal program itself; do not derive AOtherActor from AActorProtUnrel, since the unrelated read is the point.
 */
// An actor whose only member is protected.
class AActorProtUnrel : AActor
{
	protected int ProtVal = 10;
}

// An unrelated actor that tries to read the protected member.
class AOtherActor : AActor
{
	// Attempt to read ProtVal from a type that does not inherit it.
	void Foo()
	{
		AActorProtUnrel A;
		int X = A.ProtVal;
	}
}
/** @end */

/**
 * @begin protected-member-write-from-outside
 * @summary Writing a protected member from a free function is rejected. This file is the illegal program itself; do not make ProtVal public, since the outside write is the point.
 */
// An actor whose only member is protected.
class AActorProtWrite : AActor
{
	protected int ProtVal = 0;
}

// Attempt to write the protected member from a free function.
void Test()
{
	AActorProtWrite A;
	A.ProtVal = 99;
}
/** @end */

/**
 * @begin protected-method-call-from-outside
 * @summary Calling a protected method from a free function is rejected. This file is the illegal program itself; do not make InternalMethod public, since the outside call is the point.
 */
// An actor whose only method is protected.
class AActorProtMethodOut : AActor
{
	// A protected method that free functions must not call.
	protected void InternalMethod()
	{
	}
}

// Attempt to call the protected method from a free function.
void Test()
{
	AActorProtMethodOut A;
	A.InternalMethod();
}
/** @end */

/**
 * @begin variable-after-block-ends
 * @summary Using a block-local variable after the block ends is rejected. This file is the illegal program itself; do not declare X outside the block, since the out-of-scope read is the point.
 */
// Attempt to read a block-local after the block ends.
void Test()
{
	{
		int X = 1;
	}
	int Y = X;
}
/** @end */

/**
 * @begin variable-before-declaration
 * @summary Using a local before it is declared is rejected. This file is the illegal program itself; do not reorder the declarations, since the forward reference is the point.
 */
// Attempt to read a local before declaring it.
void Test()
{
	int Y = X;
	int X = 5;
}
/** @end */
