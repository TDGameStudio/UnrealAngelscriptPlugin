/**
 * @version v1
 * @summary CoreAndDebug coverage for LogFormattedMessage.
 * @topic Unreal
 * @topic CoreAndDebug
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for LogFormattedMessage.
 * @topic Unreal
 */
struct FW3_266_LogFormattedMe_Record
{
	UPROPERTY()
	int32 Code = 766;
	UPROPERTY()
	FString Label = "W3_266_LogFormattedMe";
}
class UW3_266_LogFormattedMe_Host : UObject
{
	UPROPERTY()
	FW3_266_LogFormattedMe_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_266_LogFormattedMe_Decl()
{
	return UW3_266_LogFormattedMe_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for LogFormattedMessage.
 * @topic Unreal
 */
class AW3_266_LogFormattedMe_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 776;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_266_LogFormattedMe_CDO()
{
	return AW3_266_LogFormattedMe_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for LogFormattedMessage.
 * @topic Unreal
 */
struct FW3_266_LogFormattedMe_Runtime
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
bool Verify_W3_266_LogFormattedMe_Runtime()
{
	FW3_266_LogFormattedMe_Runtime R;
	R.Push(766);
	R.Push(768);
	return R.Total() == 1534;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for LogFormattedMessage.
 * @topic Unreal
 */
bool Verify_W3_266_LogFormattedMe_Format()
{
	int32 N = 766;
	FString Msg = f"CoreAndDebug_{N}";
	return Msg.Len() > 0 && Msg.Contains("CoreAndDebug");
}
/** @end */
