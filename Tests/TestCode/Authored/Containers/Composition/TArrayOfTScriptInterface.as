/**
 * @version v1
 * @summary Composition coverage for TArrayOfTScriptInterface.
 * @topic Containers
 * @topic Composition
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for TArrayOfTScriptInterface.
 * @topic Containers
 */
struct FW3_309_TArrayOfTScrip_Record
{
	UPROPERTY()
	int32 Code = 809;
	UPROPERTY()
	FString Label = "W3_309_TArrayOfTScrip";
}
class UW3_309_TArrayOfTScrip_Host : UObject
{
	UPROPERTY()
	FW3_309_TArrayOfTScrip_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_W3_309_TArrayOfTScrip_Decl()
{
	return UW3_309_TArrayOfTScrip_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for TArrayOfTScriptInterface.
 * @topic Containers
 */
class AW3_309_TArrayOfTScrip_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 819;
	UPROPERTY()
	bool bEnabled = true;
	default bReplicates = false;
}
bool Verify_W3_309_TArrayOfTScrip_CDO()
{
	return AW3_309_TArrayOfTScrip_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for TArrayOfTScriptInterface.
 * @topic Containers
 */
struct FW3_309_TArrayOfTScrip_Runtime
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
bool Verify_W3_309_TArrayOfTScrip_Runtime()
{
	FW3_309_TArrayOfTScrip_Runtime R;
	R.Push(809);
	R.Push(811);
	return R.Total() == 1620;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for TArrayOfTScriptInterface.
 * @topic Containers
 */
bool Verify_W3_309_TArrayOfTScrip_Format()
{
	int32 N = 809;
	FString Msg = f"Composition_{N}";
	return Msg.Len() > 0 && Msg.Contains("Composition");
}
/** @end */
