/**
 * @summary Migrated Features DefaultCompileFail scenarios (11 cases).
 * @topic Unreal, Features, GameTest, CompileFail
 */

/**
 * @begin default-at-global-scope
 * @summary A default statement at global scope is rejected. Default assignments belong on a class body. This file is the illegal program itself; do not wrap it in a class.
 */
default SomeVar = 5;
/** @end */

/**
 * @begin default-in-struct
 * @summary A default statement inside a struct is rejected. Default statements belong on UCLASS / actor class bodies. This file is the illegal program itself; do not move default onto a UCLASS.
 */
struct FAttrStruct
{
	int X = 0;

	default X = 5;
}
/** @end */

/**
 * @begin default-on-method
 * @summary A default statement targeting a method is rejected. Defaults apply to properties, not functions. This file is the illegal program itself; do not replace Foo with a property.
 */
class AAttrOnMethodActor : AActor
{
	// A method that is not a valid default-statement target.
	UFUNCTION()
	void Foo()
	{
	}

	default Foo = 0;
}
/** @end */

/**
 * @begin default-on-non-existent-property
 * @summary A default statement targeting a property that does not exist is rejected. This file is the illegal program itself; do not declare NonExistentProp.
 */
class AAttrNonExistActor : AActor
{
	default NonExistentProp = 42;
}
/** @end */

/**
 * @begin defaults-only-from-u-function
 * @summary A method marked `defaults` is only accessible from default statements. Calling it from an ordinary UFUNCTION is rejected. This file is the illegal program itself; do not call BuildDefaultValue from a default statement.
 */
UCLASS()
class UDefaultsOnlyRejectTarget : UObject
{
	UPROPERTY()
	int Value = 0;

	// A defaults-only helper that may not be called from ordinary functions.
	int BuildDefaultValue() defaults
	{
		Value = 7;
		return Value;
	}

	// Illegally calls the defaults-only helper from an ordinary UFUNCTION.
	UFUNCTION()
	int Entry()
	{
		return BuildDefaultValue();
	}
}
/** @end */

/**
 * @begin default-type-mismatch
 * @summary A default statement whose value does not match the property type is rejected. This file is the illegal program itself; do not change the string literal to an int.
 */
class AAttrTypeMismatchActor : AActor
{
	UPROPERTY()
	int Health = 0;

	default Health = "hello";
}
/** @end */

/**
 * @begin default-without-semicolon
 * @summary A default statement without a terminating semicolon is rejected. This file is the illegal program itself; do not add the missing semicolon.
 */
class AAttrNoSemiActor : AActor
{
	UPROPERTY()
	int X = 0;

	default X = 5
}
/** @end */

/**
 * @begin non-constant-expression-param-default
 * @summary A non-constant expression as a parameter default is rejected. Defaults must be compile-time constants, not GlobalVal + 1. This file is the illegal program itself; do not replace the expression with a literal.
 * @topic Deferred
 */
int GlobalVal = 5;

// Illegal signature: the default is a non-constant expression.
void Foo(int X = GlobalVal + 1)
{
}
/** @end */

/**
 * @begin non-const-variable-param-default
 * @summary A non-const variable as a parameter default is rejected. Defaults must be compile-time constants, not a mutable global. This file is the illegal program itself; do not replace GlobalVal with a literal.
 * @topic Deferred
 */
int GlobalVal = 5;

// Illegal signature: the default names a non-const variable.
void Foo(int X = GlobalVal)
{
}
/** @end */

/**
 * @begin unsafe-during-construction-in-constructor
 * @summary Calling a method marked `unsafe_during_construction` from a constructor is rejected. This file is the illegal program itself; do not call UnsafeValue from Entry instead of the constructor.
 */
class UnsafeConstructorCarrier
{
	int Value = 0;

	// A method that is unsafe to call while the object is being constructed.
	int UnsafeValue() unsafe_during_construction
	{
		return 7;
	}

	// Constructor that illegally calls the unsafe method.
	UnsafeConstructorCarrier()
	{
		Value = UnsafeValue();
	}
}

// Constructs the carrier so the illegal constructor is reached.
int Entry()
{
	UnsafeConstructorCarrier@ Carrier = UnsafeConstructorCarrier();
	return Carrier.Value;
}
/** @end */

/**
 * @begin unsafe-during-construction-in-default
 * @summary Calling a method marked `unsafe_during_construction` from a default statement is rejected. This file is the illegal program itself; do not move UnsafeValue off the default statement.
 */
UCLASS()
class UUnsafeDefaultTarget : UObject
{
	UPROPERTY()
	int Value = 0;

	// A method that is unsafe to call while the object is being constructed.
	int UnsafeValue() unsafe_during_construction
	{
		return 7;
	}

	default Value = UnsafeValue();
}
/** @end */
