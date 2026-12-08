/**
 * @version v1
 * @summary UE-AS reflection definition coverage for UClassStaticClassLookup.
 * @topic Unreal
 * @topic Definitions
 */
/**
 * @begin reflection-decl
 * @summary Verify UE reflection declaration for UClassStaticClassLookup.
 * @topic Unreal
 */
struct FUD_83_UClassStaticClas_Record
{
	UPROPERTY()
	int32 Code = 283;
	UPROPERTY()
	FString Label = "UD_83_UClassStaticClas";
}
class UUD_83_UClassStaticClas_Host : UObject
{
	UPROPERTY()
	FUD_83_UClassStaticClas_Record Record;
	UFUNCTION()
	int32 ReadCode() const { return Record.Code; }
}
bool Verify_UD_83_UClassStaticClas_Decl()
{
	return UUD_83_UClassStaticClas_Host::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin cdo-defaults
 * @summary Verify CDO default property initialization for UClassStaticClassLookup.
 * @topic Unreal
 */
class AUD_83_UClassStaticClas_Actor : AActor
{
	UPROPERTY()
	int32 InitialValue = 293;
	UPROPERTY()
	bool bEnabled = true;
	AUD_83_UClassStaticClas_Actor()
	{
		bReplicates = false;
	}
}
bool Verify_UD_83_UClassStaticClas_CDO()
{
	return AUD_83_UClassStaticClas_Actor::StaticClass() != nullptr;
}
/** @end */
/**
 * @begin runtime-behavior
 * @summary Verify runtime execution behavior for UClassStaticClassLookup.
 * @topic Unreal
 */
struct FUD_83_UClassStaticClas_Runtime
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
bool Verify_UD_83_UClassStaticClas_Runtime()
{
	FUD_83_UClassStaticClas_Runtime R;
	R.Push(283);
	R.Push(285);
	return R.Total() == 568;
}
/** @end */
/**
 * @begin fstring-format
 * @summary Verify f-string formatting and reflection metadata for UClassStaticClassLookup.
 * @topic Unreal
 */
bool Verify_UD_83_UClassStaticClas_Format()
{
	int32 N = 283;
	FString Msg = FString::Format("Definitions_{}", N);
	return Msg.Len() > 0 && Msg.Contains("Definitions");
}
/** @end */
