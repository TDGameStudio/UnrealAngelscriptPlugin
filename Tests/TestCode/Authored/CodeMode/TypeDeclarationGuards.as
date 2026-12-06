/**
 * @version v1
 * @summary Fail-closed rejection of UE reflected and pure script type declarations inside transient Code Mode modules.
 * @topic CodeMode
 * @topic CodeModeBind
 *
 * reject-uclass-actor-declaration
 * reject-ustruct-declaration
 * reject-uenum-declaration
 * reject-plain-script-class
 * reject-script-interface
 * reject-script-funcdef
 */
/**
 * @begin reject-uclass-actor-declaration
 * @summary FullSource snippet attempting to declare a UCLASS AActor subclass that must be rejected fail-closed before registration.
 * @topic CodeMode
 */
UCLASS()
class ATransientLeak : AActor
{
	UPROPERTY()
	int32 LeakedScore = 0;
}

void Main()
{
	Log("UCLASS declaration in transient module must never execute.");
}
/** @end */
/**
 * @begin reject-ustruct-declaration
 * @summary FullSource snippet attempting to declare a USTRUCT that must be rejected fail-closed before registration.
 * @topic CodeMode
 */
USTRUCT()
struct FTransientData
{
	UPROPERTY()
	int32 SampleValue = 0;
}

void Main()
{
	Log("USTRUCT declaration in transient module must never execute.");
}
/** @end */
/**
 * @begin reject-uenum-declaration
 * @summary FullSource snippet attempting to declare a UENUM that must be rejected fail-closed before registration.
 * @topic CodeMode
 */
UENUM()
enum ETransientMode
{
	Alpha,
	Beta
}

void Main()
{
	Log("UENUM declaration in transient module must never execute.");
}
/** @end */
/**
 * @begin reject-plain-script-class
 * @summary FullSource snippet attempting to declare a pure script class that must be rejected fail-closed.
 * @topic CodeMode
 */
class FPlainHelper
{
	int32 Value = 42;
}

void Main()
{
	FPlainHelper Helper;
	Log(f"Plain script class value={Helper.Value}");
}
/** @end */
/**
 * @begin reject-script-interface
 * @summary FullSource snippet attempting to declare a script interface that must be rejected fail-closed.
 * @topic CodeMode
 */
interface ITransientIface
{
	void Invoke();
}

void Main()
{
	Log("Interface declaration in transient module must never execute.");
}
/** @end */
/**
 * @begin reject-script-funcdef
 * @summary FullSource snippet attempting to declare a script funcdef that must be rejected fail-closed.
 * @topic CodeMode
 */
funcdef void FTransientCallback();

void Main()
{
	Log("Funcdef declaration in transient module must never execute.");
}
/** @end */
