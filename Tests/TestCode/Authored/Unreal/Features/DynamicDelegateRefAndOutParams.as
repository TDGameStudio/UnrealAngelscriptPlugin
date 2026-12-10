/**
 * @summary Dynamic delegates with const-ref and mutable inout reference parameters.
 * @topic Unreal, Features, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin inout-and-const-ref-writeback
 * @summary Verify mutable int32& and FVector& writeback across single-cast and multicast dynamic delegates.
 */
DECLARE_DYNAMIC_DELEGATE_TwoParams(FRefMutateDel, const FString&, Tag, int32&, Counter);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FVecRefMulti, FVector&, Pos);

UCLASS()
class URefParamReceiver : UObject
{
	FString LastTag;

	UFUNCTION()
	void BumpCounter(const FString& Tag, int32& Counter)
	{
		LastTag = Tag;
		Counter += 15;
	}

	UFUNCTION()
	void ShiftX(FVector& Pos)
	{
		Pos.X += 4.0;
	}

	UFUNCTION()
	void ShiftY(FVector& Pos)
	{
		Pos.Y += 6.0;
	}
}

int VerifyGroup()
{
	URefParamReceiver R = Cast<URefParamReceiver>(NewObject(GetTransientPackage(), URefParamReceiver::StaticClass()));

	FRefMutateDel D;
	D.BindUFunction(R, FName("BumpCounter"));
	int32 Counter = 5;
	D.Execute("Step1", Counter);
	if (R.LastTag != "Step1" || Counter != 20) return 1;

	FVecRefMulti M;
	M.AddDynamic(R, FName("ShiftX"));
	M.AddDynamic(R, FName("ShiftY"));
	FVector Pos(1.0, 2.0, 3.0);
	M.Broadcast(Pos);
	if (Pos.X != 5.0 || Pos.Y != 8.0 || Pos.Z != 3.0) return 2;
	return 0;
}
/** @end */
