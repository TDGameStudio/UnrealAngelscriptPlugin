/**
 * @version v1
 * @summary Explicit Throw on unhandled out-of-range enum value triggers runtime exception.
 * @topic Language
 * @topic Execution
 * @topic RuntimeFail
 *
 * InvalidEnumSwitchRuntimeFail // Explicit Throw on unhandled out-of-range enum value triggers runtime exception.
 */
/**
 * @begin InvalidEnumSwitchRuntimeFail
 * @summary Explicit Throw on unhandled out-of-range enum value triggers runtime exception.
 * @topic Language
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
