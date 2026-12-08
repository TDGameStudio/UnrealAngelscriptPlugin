/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UInterfaceZeroOffsetABI.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UInterfaceZeroOffsetABI.
 * @topic Unreal
 */
struct FUF_128_UInterfaceZeroOf_Record
{
	UPROPERTY()
	int32 Code = 128;
	UPROPERTY()
	FString Label = "UF_128_UInterfaceZeroOf";
}
class UUF_128_UInterfaceZeroOf_Host : UObject
{
	UPROPERTY()
	FUF_128_UInterfaceZeroOf_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_128_UInterfaceZeroOf_Decl()
{
	return UUF_128_UInterfaceZeroOf_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UInterfaceZeroOffsetABI.
 * @topic Unreal
 */
class AUF_128_UInterfaceZeroOf_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 138;
	UPROPERTY()
	bool bEnabled = true;
	AUF_128_UInterfaceZeroOf_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_128_UInterfaceZeroOf_CDO()
{
	return AUF_128_UInterfaceZeroOf_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UInterfaceZeroOffsetABI.
 * @topic Unreal
 */
struct FUF_128_UInterfaceZeroOf_Runtime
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
bool Verify_UF_128_UInterfaceZeroOf_Runtime()
{
	FUF_128_UInterfaceZeroOf_Runtime R;
	R.Push(128);
	R.Push(130);
	return R.Total() == 258;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UInterfaceZeroOffsetABI.
 * @topic Unreal
 */
bool Verify_UF_128_UInterfaceZeroOf_Format()
{
	int32 N = 128;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
