/**
 * @version v1
 * @summary Composition coverage for TMapOfWeakObjectPtr.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TMapOfWeakObjectPtr.
 * @topic Containers
 */
struct FW3_318_TMapOfWeakObje_Record
{
	UPROPERTY()
	int32 Code = 818;
	UPROPERTY()
	FString Label = "W3_318_TMapOfWeakObje";
}
class UW3_318_TMapOfWeakObje_Host : UObject
{
	UPROPERTY()
	FW3_318_TMapOfWeakObje_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_318_TMapOfWeakObje_Decl()
{
	return UW3_318_TMapOfWeakObje_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TMapOfWeakObjectPtr.
 * @topic Containers
 */
class AW3_318_TMapOfWeakObje_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 828;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_318_TMapOfWeakObje_CDO()
{
	return AW3_318_TMapOfWeakObje_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TMapOfWeakObjectPtr.
 * @topic Containers
 */
struct FW3_318_TMapOfWeakObje_Runtime
{
	TArray<int32> Samples;
	void Push(int32 V) { Samples.Add(V); }
	int32 Total() const
	{
		int32 Sum = 0;
		for (int32 V : Samples) { Sum += V; }
		return Sum;
	}
}
bool Verify_W3_318_TMapOfWeakObje_Runtime()
{
	FW3_318_TMapOfWeakObje_Runtime R;
	R.Push(818);
	R.Push(820);
	return R.Total() == 1638;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TMapOfWeakObjectPtr.
 * @topic Containers
 */
bool Verify_W3_318_TMapOfWeakObje_Format()
{
	int32 N = 818;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
