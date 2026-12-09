/**
 * @summary Assignment and compound assignment forms without observation wrappers.
 * @topic Language, Operators, CoreHost, Positive, JIT
 */

/**
 * @begin assign-int
 * @summary Plain assignment to an integer local.
 */
int AssignInt()
{
	int X = 0;
	X = 5;
	return X;
}
/** @end */

/**
 * @begin assign-float
 * @summary Plain assignment to a float local.
 */
float AssignFloat()
{
	float X = 0.0f;
	X = 1.5f;
	return X;
}
/** @end */

/**
 * @begin assign-bool
 * @summary Plain assignment to a bool local.
 */
bool AssignBool()
{
	bool Flag = false;
	Flag = true;
	return Flag;
}
/** @end */

/**
 * @begin add-assign-int
 * @summary Integer plus-assign.
 */
int AddAssignInt()
{
	int X = 0;
	X += 5;
	return X;
}
/** @end */

/**
 * @begin sub-assign-int
 * @summary Integer minus-assign.
 */
int SubAssignInt()
{
	int X = 10;
	X -= 3;
	return X;
}
/** @end */

/**
 * @begin mul-assign-int
 * @summary Integer multiply-assign.
 */
int MulAssignInt()
{
	int X = 2;
	X *= 3;
	return X;
}
/** @end */

/**
 * @begin div-assign-int
 * @summary Integer divide-assign.
 */
int DivAssignInt()
{
	int X = 10;
	X /= 2;
	return X;
}
/** @end */

/**
 * @begin mod-assign-int
 * @summary Integer remainder-assign.
 */
int ModAssignInt()
{
	int X = 10;
	X %= 3;
	return X;
}
/** @end */

/**
 * @begin power-assign-int
 * @summary Integer power-assign using the live **= token.
 */
int PowerAssignInt()
{
	int X = 2;
	X **= 3;
	return X;
}
/** @end */

/**
 * @begin and-assign-int
 * @summary Integer bitwise and-assign using the live &= token.
 */
int AndAssignInt()
{
	int X = 255;
	X &= 15;
	return X;
}
/** @end */

/**
 * @begin or-assign-int
 * @summary Integer bitwise or-assign using the live |= token.
 */
int OrAssignInt()
{
	int X = 0;
	X |= 255;
	return X;
}
/** @end */

/**
 * @begin xor-assign-int
 * @summary Integer bitwise xor-assign using the live ^= token.
 */
int XorAssignInt()
{
	int X = 255;
	X ^= 15;
	return X;
}
/** @end */

/**
 * @begin shift-left-assign-int
 * @summary Integer shift-left-assign using the live <<= token.
 */
int ShiftLeftAssignInt()
{
	int X = 1;
	X <<= 4;
	return X;
}
/** @end */

/**
 * @begin shift-right-assign-int
 * @summary Integer shift-right-assign using the live >>= token.
 */
int ShiftRightAssignInt()
{
	int X = 16;
	X >>= 2;
	return X;
}
/** @end */

/**
 * @begin shift-right-arith-assign-int
 * @summary Integer arithmetic shift-right-assign using the live >>>= token.
 */
int ShiftRightArithAssignInt()
{
	int X = -8;
	X >>>= 2;
	return X;
}
/** @end */

/**
 * @begin string-concatenation-plus-assign
 * @summary Plus-assign concatenates onto a string local.
 */
string ConcatAssign()
{
	string Text = "Hello";
	Text += " World";
	return Text;
}
/** @end */
