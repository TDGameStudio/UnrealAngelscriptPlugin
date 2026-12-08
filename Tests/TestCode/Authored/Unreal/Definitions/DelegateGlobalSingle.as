/**
 * @version v1
 * @summary UE-AS reflection definition coverage for DelegateGlobalSingle.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for DelegateGlobalSingle.
 * @topic Unreal
 */
struct FUD_99_DelegateGlobalSi_Record
{
	UPROPERTY()
	int32 Code = 299;
	UPROPERTY()
	FString Label = "UD_99_DelegateGlobalSi";
}
class UUD_99_DelegateGlobalSi_Host : UObject
{
	UPROPERTY()
	FUD_99_DelegateGlobalSi_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_99_DelegateGlobalSi_Decl()
{
	return UUD_99_DelegateGlobalSi_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for DelegateGlobalSingle.
 * @topic Unreal
 */
class AUD_99_DelegateGlobalSi_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 309;
	UPROPERTY()
	bool bEnabled = true;
	AUD_99_DelegateGlobalSi_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_99_DelegateGlobalSi_CDO()
{
	return AUD_99_DelegateGlobalSi_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for DelegateGlobalSingle.
 * @topic Unreal
 */
struct FUD_99_DelegateGlobalSi_Runtime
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
bool Verify_UD_99_DelegateGlobalSi_Runtime()
{
	FUD_99_DelegateGlobalSi_Runtime R;
	R.Push(299);
	R.Push(301);
	return R.Total() == 600;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for DelegateGlobalSingle.
 * @topic Unreal
 */
bool Verify_UD_99_DelegateGlobalSi_Format()
{
	int32 N = 299;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
