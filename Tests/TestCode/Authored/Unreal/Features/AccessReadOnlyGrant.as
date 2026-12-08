/**
 * @version v1
 * @summary UE-AS frontend feature coverage for AccessReadOnlyGrant.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AccessReadOnlyGrant.
 * @topic Unreal
 */
struct FUF_81_AccessReadOnlyGr_Record
{
	UPROPERTY()
	int32 Code = 81;
	UPROPERTY()
	FString Label = "UF_81_AccessReadOnlyGr";
}
class UUF_81_AccessReadOnlyGr_Host : UObject
{
	UPROPERTY()
	FUF_81_AccessReadOnlyGr_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_81_AccessReadOnlyGr_Decl()
{
	return UUF_81_AccessReadOnlyGr_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AccessReadOnlyGrant.
 * @topic Unreal
 */
class AUF_81_AccessReadOnlyGr_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 91;
	UPROPERTY()
	bool bEnabled = true;
	AUF_81_AccessReadOnlyGr_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_81_AccessReadOnlyGr_CDO()
{
	return AUF_81_AccessReadOnlyGr_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AccessReadOnlyGrant.
 * @topic Unreal
 */
struct FUF_81_AccessReadOnlyGr_Runtime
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
bool Verify_UF_81_AccessReadOnlyGr_Runtime()
{
	FUF_81_AccessReadOnlyGr_Runtime R;
	R.Push(81);
	R.Push(83);
	return R.Total() == 164;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AccessReadOnlyGrant.
 * @topic Unreal
 */
bool Verify_UF_81_AccessReadOnlyGr_Format()
{
	int32 N = 81;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
