/**
 * @summary Explicit Throw on unhandled out-of-range enum value triggers runtime exception.
 * @topic Language, Execution, RuntimeFail, RuntimeTest
 */

/**
 * @begin InvalidEnumSwitchRuntimeFail
 * @summary Explicit Throw on unhandled out-of-range enum value triggers runtime exception.
 */
enum EStage { Init = 0, Run = 1 }
int32 RunInvalidEnum(int32 Raw)
{
	if (Raw != int32(EStage::Init) && Raw != int32(EStage::Run))
	{
		Throw("Out-of-range enum discriminant");
	}
	return Raw;
}
int32 EntryInvalidEnum() { return RunInvalidEnum(99); }
/** @end */
