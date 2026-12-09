/**
 * @version v1
 * @summary Ordinary delegate payload binding and overload resolution.
 * @topic Language
 * @topic Delegate
 *
 * overload-resolution-and-payload    // Select matching overload and bind value payloads.
 */
/**
 * @begin overload-resolution-and-payload
 * @summary Select matching overload and bind value payloads.
 * @topic Delegate
 */
DECLARE_DELEGATE_RetVal_OneParam(int, FUnaryInt, int);

int Compute(int X) { return X + 1; }
int Compute(int X, int Bonus) { return X + Bonus; }
float Compute(float X) { return X * 2.0f; }

int ExercisePayloadAndOverload()
{
	FUnaryInt D1;
	D1.Bind(Compute);
	int A = D1.Execute(10);

	FUnaryInt D2;
	D2.Bind(Compute, 5);
	int B = D2.Execute(10);
	return A + B;
}
/** @end */
