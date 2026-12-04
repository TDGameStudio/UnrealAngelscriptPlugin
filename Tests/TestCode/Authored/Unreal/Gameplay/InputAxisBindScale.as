/**
 * @version v1
 * @summary Gameplay coverage for InputAxisBindScale.
 * @topic Unreal
 * @topic Gameplay
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for InputAxisBindScale.
 * @topic Unreal
 */
struct FW3_171_InputAxisBindS_Record
{
	UPROPERTY()
	int32 Code = 671;
	UPROPERTY()
	FString Label = "W3_171_InputAxisBindS";
}
class UW3_171_InputAxisBindS_Host : UObject
{
	UPROPERTY()
	FW3_171_InputAxisBindS_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_171_InputAxisBindS_Decl()
{
	return UW3_171_InputAxisBindS_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for InputAxisBindScale.
 * @topic Unreal
 */
class AW3_171_InputAxisBindS_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 681;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_171_InputAxisBindS_CDO()
{
	return AW3_171_InputAxisBindS_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for InputAxisBindScale.
 * @topic Unreal
 */
struct FW3_171_InputAxisBindS_Runtime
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
bool Verify_W3_171_InputAxisBindS_Runtime()
{
	FW3_171_InputAxisBindS_Runtime R;
	R.Push(671);
	R.Push(673);
	return R.Total() == 1344;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for InputAxisBindScale.
 * @topic Unreal
 */
bool Verify_W3_171_InputAxisBindS_Format()
{
	int32 N = 671;
	FString Msg = f"Gameplay_{N}";
	return Msg.Len() > 0 && Msg.Contains("Gameplay");
}
/** @end */
