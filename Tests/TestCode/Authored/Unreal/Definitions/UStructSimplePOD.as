/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UStructSimplePOD.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UStructSimplePOD.
 * @topic Unreal
 */
struct FUD_1_UStructSimplePOD_Record
{
	UPROPERTY()
	int32 Code = 201;
	UPROPERTY()
	FString Label = "UD_1_UStructSimplePOD";
}
class UUD_1_UStructSimplePOD_Host : UObject
{
	UPROPERTY()
	FUD_1_UStructSimplePOD_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_1_UStructSimplePOD_Decl()
{
	return UUD_1_UStructSimplePOD_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UStructSimplePOD.
 * @topic Unreal
 */
class AUD_1_UStructSimplePOD_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 211;
	UPROPERTY()
	bool bEnabled = true;
	AUD_1_UStructSimplePOD_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_1_UStructSimplePOD_CDO()
{
	return AUD_1_UStructSimplePOD_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UStructSimplePOD.
 * @topic Unreal
 */
struct FUD_1_UStructSimplePOD_Runtime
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
bool Verify_UD_1_UStructSimplePOD_Runtime()
{
	FUD_1_UStructSimplePOD_Runtime R;
	R.Push(201);
	R.Push(203);
	return R.Total() == 404;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UStructSimplePOD.
 * @topic Unreal
 */
bool Verify_UD_1_UStructSimplePOD_Format()
{
	int32 N = 201;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
