/**
 * @summary Value, reference, in, and inout parameter combinations.
 * @topic Language, Syntax, CoreHost, Positive, JIT
 */

/**
 * @begin parameters
 * @summary By-value, const-in, out, and inout integer parameters.
 */
int ValueParam(int Amount)
{
	return Amount + 1;
}

int ConstInParam(const int& Amount)
{
	return Amount;
}

void OutParam(int& Amount)
{
	Amount = 4;
}

void InOutParam(int& Amount)
{
	Amount += 1;
}

int UseDirections()
{
	int Value = ValueParam(1);
	int Read = ConstInParam(Value);
	int Written = 0;
	OutParam(Written);
	InOutParam(Written);
	return Read + Written;
}
/** @end */

/**
 * @begin bool-in-out-parameter
 * @summary Positive language form retained from legacy bool in out parameter.
 */
void Toggle(bool& b)
	{
		b = !b;
	}
/** @end */

/**
 * @begin bool-out-parameter
 * @summary Positive language form retained from legacy bool out parameter.
 */
void SetTrue(bool& b)
	{
		b = true;
	}
/** @end */

/**
 * @begin bool-reference-in-parameter
 * @summary Positive language form retained from legacy bool reference in parameter.
 */
bool PassThrough(const bool& b)
	{
		return b;
	}
/** @end */

/**
 * @begin bool-value-parameters
 * @summary Positive language form retained from legacy bool value parameters.
 */
bool Negate(bool b)
	{
		return !b;
	}
/** @end */

/**
 * @begin float-in-out-parameters
 * @summary Positive language form retained from legacy float in out parameters.
 */
void SquareFloat(float& X)
	{
		X = X * X;
	}

	void SquareDouble(double& X)
	{
		X = X * X;
	}
/** @end */

/**
 * @begin float-out-parameters
 * @summary Positive language form retained from legacy float out parameters.
 */
void WriteFloat(float& X)
	{
		X = 3.14159f;
	}

	void WriteDouble(double& X)
	{
		X = 2.71828;
	}

	void WriteFloatPair(float Seed, float& A, float& B)
	{
		A = Seed + 1.0f;
		B = Seed + 2.0f;
	}

	void WriteDoublePair(double Seed, double& A, double& B)
	{
		A = Seed + 1.0;
		B = Seed + 2.0;
	}
/** @end */

/**
 * @begin float-reference-in-parameters
 * @summary Positive language form retained from legacy float reference in parameters.
 */
float AcceptFloatIn(const float& X)
	{
		return X * 2.0f;
	}

	double AcceptDoubleIn(const double& X)
	{
		return X * 3.0;
	}
/** @end */

/**
 * @begin float-value-parameters
 * @summary Positive language form retained from legacy float value parameters.
 */
float AcceptFloat(float X)
	{
		return X + 1.5f;
	}

	double AcceptDouble(double X)
	{
		return X + 2.5;
	}
/** @end */

/**
 * @begin function-parameters-multiple-out
 * @summary Positive language form retained from legacy function parameters multiple out.
 */
void SetPair(bool& First, bool& Second)
	{
		First = true;
		Second = false;
	}
/** @end */

/**
 * @begin int-family-in-out-parameters
 * @summary Positive language form retained from legacy int family in out parameters.
 */
void DoubleInt8(int8& x)
	{
		x *= 2;
	}

	void DoubleInt16(int16& x)
	{
		x *= 2;
	}

	void DoubleInt(int& x)
	{
		x *= 2;
	}

	void IncrementInt64(int64& x)
	{
		x += 1000;
	}

	void DoubleUInt8(uint8& x)
	{
		x *= 2;
	}

	void DoubleUInt16(uint16& x)
	{
		x *= 2;
	}

	void DecrementUInt(uint& x)
	{
		x -= 50;
	}

	void IncrementUInt64(uint64& x)
	{
		x += 1000;
	}
/** @end */

/**
 * @begin int-family-out-parameters
 * @summary Positive language form retained from legacy int family out parameters.
 */
void WriteInt8(int8& x)
	{
		x = 127;
	}

	void WriteInt16(int16& x)
	{
		x = 30000;
	}

	void WriteInt(int& x)
	{
		x = 42;
	}

	void WriteInt64(int64& x)
	{
		x = 10000000000;
	}

	void WriteUInt8(uint8& x)
	{
		x = 255;
	}

	void WriteUInt16(uint16& x)
	{
		x = 60000;
	}

	void WriteUInt(uint& x)
	{
		x = 3000000000;
	}

	void WriteUInt64(uint64& x)
	{
		x = 18000000000000000000;
	}

	void MultipleOut(int& a, int& b)
	{
		a = 10;
		b = 20;
	}
/** @end */

/**
 * @begin int-family-reference-in-parameters
 * @summary Positive language form retained from legacy int family reference in parameters.
 */
int8 AcceptInt8In(const int8& x)
	{
		return x + 10;
	}

	int16 AcceptInt16In(const int16& x)
	{
		return x + 100;
	}

	int AcceptIntIn(const int& x)
	{
		return x * 3;
	}

	int64 AcceptInt64In(const int64& x)
	{
		return x + 1;
	}

	uint8 AcceptUInt8In(const uint8& x)
	{
		return x + 5;
	}

	uint16 AcceptUInt16In(const uint16& x)
	{
		return x + 50;
	}

	uint AcceptUIntIn(const uint& x)
	{
		return x - 100;
	}

	uint64 AcceptUInt64In(const uint64& x)
	{
		return x + 1000;
	}
/** @end */

/**
 * @begin int-family-value-parameters
 * @summary Positive language form retained from legacy int family value parameters.
 */
int8 AcceptInt8(int8 x)
	{
		return x + 1;
	}

	int16 AcceptInt16(int16 x)
	{
		return x + 100;
	}

	int AcceptInt(int x)
	{
		return x * 2;
	}

	int64 AcceptInt64(int64 x)
	{
		return x + 1000000;
	}

	uint8 AcceptUInt8(uint8 x)
	{
		return x + 1;
	}

	uint16 AcceptUInt16(uint16 x)
	{
		return x + 1000;
	}

	uint AcceptUInt(uint x)
	{
		return x + 100;
	}

	uint64 AcceptUInt64(uint64 x)
	{
		return x + 1000000000000;
	}
/** @end */

/**
 * @begin reference-write-parameter
 * @summary Positive language form retained from legacy reference write parameter.
 */
void Foo(int& Out)
	{
		Out = 42;
	}
/** @end */

/**
 * @begin script-quat-value-parameters
 * @summary Authored language form for script quat value parameters.
 */
struct FScriptQuat
{
	float X;
	float Y;
	float Z;
	float W;
}

FScriptQuat ScaleQuat(FScriptQuat Value)
{
	Value.X *= 2.0f;
	Value.Y *= 2.0f;
	Value.Z *= 2.0f;
	Value.W *= 2.0f;
	return Value;
}
/** @end */

/**
 * @begin script-quat-out-parameters
 * @summary Authored language form for script quat out parameters.
 */
struct FScriptQuat
{
	float X;
	float Y;
	float Z;
	float W;
}

void Identity(FScriptQuat& Value)
{
	Value.X = 0.0f;
	Value.Y = 0.0f;
	Value.Z = 0.0f;
	Value.W = 1.0f;
}
/** @end */

/**
 * @begin string-value-parameters
 * @summary A string received by value.
 */
string Prefix(string Text)
{
	return "[" + Text + "]";
}
/** @end */

/**
 * @begin string-in-parameter
 * @summary A const-in string parameter.
 */
int LengthOf(const string& Text)
{
	return Text.length();
}
/** @end */

/**
 * @begin string-out-parameter
 * @summary A string written through an out parameter.
 */
void WriteHello(string& Text)
{
	Text = "Hello";
}
/** @end */

/**
 * @begin string-inout-parameter
 * @summary A string updated through an inout parameter.
 */
void AppendMark(string& Text)
{
	Text += "!";
}
/** @end */
