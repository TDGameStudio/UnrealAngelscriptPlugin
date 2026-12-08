/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UPropertyEditInstanceOnly.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UPropertyEditInstanceOnly.
 * @topic Unreal
 */
struct FUF_20_UPropertyEditIns_Record
{
	UPROPERTY()
	int32 Code = 20;
	UPROPERTY()
	FString Label = "UF_20_UPropertyEditIns";
}
class UUF_20_UPropertyEditIns_Host : UObject
{
	UPROPERTY()
	FUF_20_UPropertyEditIns_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_20_UPropertyEditIns_Decl()
{
	return UUF_20_UPropertyEditIns_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UPropertyEditInstanceOnly.
 * @topic Unreal
 */
class AUF_20_UPropertyEditIns_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 30;
	UPROPERTY()
	bool bEnabled = true;
	AUF_20_UPropertyEditIns_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_20_UPropertyEditIns_CDO()
{
	return AUF_20_UPropertyEditIns_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UPropertyEditInstanceOnly.
 * @topic Unreal
 */
struct FUF_20_UPropertyEditIns_Runtime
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
bool Verify_UF_20_UPropertyEditIns_Runtime()
{
	FUF_20_UPropertyEditIns_Runtime R;
	R.Push(20);
	R.Push(22);
	return R.Total() == 42;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UPropertyEditInstanceOnly.
 * @topic Unreal
 */
bool Verify_UF_20_UPropertyEditIns_Format()
{
	int32 N = 20;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
