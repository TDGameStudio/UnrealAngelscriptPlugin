/**
 * @version v1
 * @summary Fail-closed bytecode rejection of transient function pointer escapes (asBC_FuncPtr) in FullSource snippets.
 * @topic CodeMode
 * @topic CodeModeBind
 *
 * reject-local-callback-funcptr
 * allow-direct-local-helper-call
 */
/**
 * @begin reject-local-callback-funcptr
 * @summary FullSource snippet defining a local helper and taking its function handle (@LocalCallback) to trigger asBC_FuncPtr escape rejection.
 * @topic CodeMode
 */
void LocalCallback()
{
	UE_LOGFMT(LogAngelscript, Log, "Transient local callback must never escape.");
}

void Main()
{
	auto CallbackHandle = @LocalCallback;
	if (CallbackHandle != nullptr)
	{
		UE_LOGFMT(LogAngelscript, Log, "Captured transient function handle.");
	}
}
/** @end */
/**
 * @begin allow-direct-local-helper-call
 * @summary FullSource control snippet calling a local helper directly without taking a function handle, verifying no false positive.
 * @topic CodeMode
 */
int32 ComputeDirectChecksum(int32 Seed, int32 Factor)
{
	return (Seed * Factor) + 7;
}

FString Main()
{
	int32 Checksum = ComputeDirectChecksum(11, 3);
	UE_LOGFMT(LogAngelscript, Log, "Direct local helper call checksum={}", Checksum);
	return FString::Format("{}", Checksum);
}
/** @end */
