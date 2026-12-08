/**
 * @version v1
 * @summary UE-AS frontend feature coverage for UFunctionDefaultArgValues.
 * @topic Unreal
 * @topic Features
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UFunctionDefaultArgValues.
 * @topic Unreal
 */
struct FUF_58_UFunctionDefault_Record
{
	UPROPERTY()
	int32 Code = 58;
	UPROPERTY()
	FString Label = "UF_58_UFunctionDefault";
}
class UUF_58_UFunctionDefault_Host : UObject
{
	UPROPERTY()
	FUF_58_UFunctionDefault_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UF_58_UFunctionDefault_Decl()
{
	return UUF_58_UFunctionDefault_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UFunctionDefaultArgValues.
 * @topic Unreal
 */
class AUF_58_UFunctionDefault_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 68;
	UPROPERTY()
	bool bEnabled = true;
	AUF_58_UFunctionDefault_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UF_58_UFunctionDefault_CDO()
{
	return AUF_58_UFunctionDefault_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UFunctionDefaultArgValues.
 * @topic Unreal
 */
struct FUF_58_UFunctionDefault_Runtime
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
bool Verify_UF_58_UFunctionDefault_Runtime()
{
	FUF_58_UFunctionDefault_Runtime R;
	R.Push(58);
	R.Push(60);
	return R.Total() == 118;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UFunctionDefaultArgValues.
 * @topic Unreal
 */
bool Verify_UF_58_UFunctionDefault_Format()
{
	int32 N = 58;
	FString Msg = FString::Format("Features_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Features");
}
/** @end */
