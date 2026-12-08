/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UClassInterfaceQuery.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassInterfaceQuery.
 * @topic Unreal
 */
struct FUD_86_UClassInterfaceQ_Record
{
	UPROPERTY()
	int32 Code = 286;
	UPROPERTY()
	FString Label = "UD_86_UClassInterfaceQ";
}
class UUD_86_UClassInterfaceQ_Host : UObject
{
	UPROPERTY()
	FUD_86_UClassInterfaceQ_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_86_UClassInterfaceQ_Decl()
{
	return UUD_86_UClassInterfaceQ_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassInterfaceQuery.
 * @topic Unreal
 */
class AUD_86_UClassInterfaceQ_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 296;
	UPROPERTY()
	bool bEnabled = true;
	AUD_86_UClassInterfaceQ_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_86_UClassInterfaceQ_CDO()
{
	return AUD_86_UClassInterfaceQ_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassInterfaceQuery.
 * @topic Unreal
 */
struct FUD_86_UClassInterfaceQ_Runtime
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
bool Verify_UD_86_UClassInterfaceQ_Runtime()
{
	FUD_86_UClassInterfaceQ_Runtime R;
	R.Push(286);
	R.Push(288);
	return R.Total() == 574;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassInterfaceQuery.
 * @topic Unreal
 */
bool Verify_UD_86_UClassInterfaceQ_Format()
{
	int32 N = 286;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
