/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UClassDefaultConfig.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassDefaultConfig.
 * @topic Unreal
 */
struct FUF_6_UClassDefaultCon_Record
{
	UPROPERTY()
	int32 Code = 6;
	UPROPERTY()
	FString Label = "UF_6_UClassDefaultCon";
}
class UUF_6_UClassDefaultCon_Host : UObject
{
	UPROPERTY()
	FUF_6_UClassDefaultCon_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_6_UClassDefaultCon_Decl()
{
	return UUF_6_UClassDefaultCon_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassDefaultConfig.
 * @topic Unreal
 */
class AUF_6_UClassDefaultCon_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 16;
	UPROPERTY()
	bool bEnabled = true;
	AUF_6_UClassDefaultCon_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_6_UClassDefaultCon_CDO()
{
	return AUF_6_UClassDefaultCon_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassDefaultConfig.
 * @topic Unreal
 */
struct FUF_6_UClassDefaultCon_Runtime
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
bool Verify_UF_6_UClassDefaultCon_Runtime()
{
	FUF_6_UClassDefaultCon_Runtime R;
	R.Push(6);
	R.Push(8);
	return R.Total() == 14;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassDefaultConfig.
 * @topic Unreal
 */
bool Verify_UF_6_UClassDefaultCon_Format()
{
	int32 N = 6;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
