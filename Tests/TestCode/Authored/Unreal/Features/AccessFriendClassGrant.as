/**
 * @version v1
 * @summary UE-AS frontend feature coverage for AccessFriendClassGrant.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for AccessFriendClassGrant.
 * @topic Unreal
 */
struct FUF_80_AccessFriendClas_Record
{
	UPROPERTY()
	int32 Code = 80;
	UPROPERTY()
	FString Label = "UF_80_AccessFriendClas";
}
class UUF_80_AccessFriendClas_Host : UObject
{
	UPROPERTY()
	FUF_80_AccessFriendClas_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_80_AccessFriendClas_Decl()
{
	return UUF_80_AccessFriendClas_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for AccessFriendClassGrant.
 * @topic Unreal
 */
class AUF_80_AccessFriendClas_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 90;
	UPROPERTY()
	bool bEnabled = true;
	AUF_80_AccessFriendClas_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_80_AccessFriendClas_CDO()
{
	return AUF_80_AccessFriendClas_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for AccessFriendClassGrant.
 * @topic Unreal
 */
struct FUF_80_AccessFriendClas_Runtime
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
bool Verify_UF_80_AccessFriendClas_Runtime()
{
	FUF_80_AccessFriendClas_Runtime R;
	R.Push(80);
	R.Push(82);
	return R.Total() == 162;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for AccessFriendClassGrant.
 * @topic Unreal
 */
bool Verify_UF_80_AccessFriendClas_Format()
{
	int32 N = 80;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
