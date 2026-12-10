/**
 * @summary Implicit numeric widening and narrowing conversion forms.
 * @topic Language, Casting, JIT
 */

/**
 * @begin implicit-int-to-float
 * @summary Authored language form for implicit int to float.
 * @topic CoreTest
 */
float ImplicitIntToFloat()
{
	int Value = 3;
	float Wide = Value;
	return Wide;
}
/** @end */

/**
 * @begin implicit-float-to-int
 * @summary Authored language form for implicit float to int.
 * @topic CoreTest
 */
int ImplicitFloatToInt()
{
	float Value = 3.9f;
	int Narrow = Value;
	return Narrow;
}
/** @end */

/**
 * @begin implicit-int-to-int64
 * @summary Authored language form for implicit int to int64.
 * @topic CoreTest
 */
int64 ImplicitIntToInt64()
{
	int Value = 7;
	int64 Wide = Value;
	return Wide;
}
/** @end */

/**
 * @begin implicit-int64-to-int
 * @summary Authored language form for implicit int64 to int.
 * @topic CoreTest
 */
int ImplicitInt64ToInt()
{
	int64 Value = 9;
	int Narrow = Value;
	return Narrow;
}
/** @end */

/**
 * @begin implicit-uint8-to-int
 * @summary Authored language form for implicit uint8 to int.
 * @topic CoreTest
 */
int ImplicitUint8ToInt()
{
	uint8 Value = 5;
	int Wide = Value;
	return Wide;
}
/** @end */

/**
 * @begin implicit-float-to-uint8
 * @summary Authored language form for implicit float to uint8.
 * @topic RuntimeTest, Deferred
 */
uint8 ImplicitFloatToUint8()
{
	float Value = 2.2f;
	uint8 Narrow = Value;
	return Narrow;
}
/** @end */

/**
 * @begin implicit-literal-to-float
 * @summary Authored language form for implicit literal to float.
 * @topic CoreTest
 */
float ImplicitLiteralToFloat()
{
	float Value = 4;
	return Value;
}
/** @end */

/**
 * @begin implicit-bool-to-int
 * @summary Authored language form for implicit bool to int.
 * @topic RuntimeTest, Deferred
 */
int ImplicitBoolToInt()
{
	bool Flag = true;
	int Value = Flag;
	return Value;
}
/** @end */

/**
 * @begin numeric-enum-conversions
 * @summary Authored language form for numeric enum conversions.
 * @topic CoreTest
 */
enum ELane
{
	Low = 1,
	High = 4
}

int EnumToInt()
{
	ELane Lane = ELane::High;
	return int(Lane);
}

ELane IntToEnum()
{
	return ELane(1);
}
/** @end */
