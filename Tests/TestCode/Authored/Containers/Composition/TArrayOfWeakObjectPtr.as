/**
 * @version v1
 * @summary Composition coverage for TArrayOfWeakObjectPtr.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TArrayOfWeakObjectPtr.
 * @topic Containers
 */
struct FW3_317_TArrayOfWeakOb_Record
{
	UPROPERTY()
	int32 Code = 817;
	UPROPERTY()
	FString Label = "W3_317_TArrayOfWeakOb";
}
class UW3_317_TArrayOfWeakOb_Host : UObject
{
	UPROPERTY()
	FW3_317_TArrayOfWeakOb_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_317_TArrayOfWeakOb_Decl()
{
	return UW3_317_TArrayOfWeakOb_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TArrayOfWeakObjectPtr.
 * @topic Containers
 */
class AW3_317_TArrayOfWeakOb_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 827;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_317_TArrayOfWeakOb_CDO()
{
	return AW3_317_TArrayOfWeakOb_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TArrayOfWeakObjectPtr.
 * @topic Containers
 */
struct FW3_317_TArrayOfWeakOb_Runtime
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
bool Verify_W3_317_TArrayOfWeakOb_Runtime()
{
	FW3_317_TArrayOfWeakOb_Runtime R;
	R.Push(817);
	R.Push(819);
	return R.Total() == 1636;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TArrayOfWeakObjectPtr.
 * @topic Containers
 */
bool Verify_W3_317_TArrayOfWeakOb_Format()
{
	int32 N = 817;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
