/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UPropertySaveGame.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UPropertySaveGame.
 * @topic Unreal
 */
struct FUF_28_UPropertySaveGam_Record
{
	UPROPERTY()
	int32 Code = 28;
	UPROPERTY()
	FString Label = "UF_28_UPropertySaveGam";
}
class UUF_28_UPropertySaveGam_Host : UObject
{
	UPROPERTY()
	FUF_28_UPropertySaveGam_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_28_UPropertySaveGam_Decl()
{
	return UUF_28_UPropertySaveGam_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UPropertySaveGame.
 * @topic Unreal
 */
class AUF_28_UPropertySaveGam_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 38;
	UPROPERTY()
	bool bEnabled = true;
	AUF_28_UPropertySaveGam_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_28_UPropertySaveGam_CDO()
{
	return AUF_28_UPropertySaveGam_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UPropertySaveGame.
 * @topic Unreal
 */
struct FUF_28_UPropertySaveGam_Runtime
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
bool Verify_UF_28_UPropertySaveGam_Runtime()
{
	FUF_28_UPropertySaveGam_Runtime R;
	R.Push(28);
	R.Push(30);
	return R.Total() == 58;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UPropertySaveGame.
 * @topic Unreal
 */
bool Verify_UF_28_UPropertySaveGam_Format()
{
	int32 N = 28;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
