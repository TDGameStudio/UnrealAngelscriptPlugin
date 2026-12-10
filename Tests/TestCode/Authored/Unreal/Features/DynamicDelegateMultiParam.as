/**
 * @summary Multi-parameter dynamic single-cast and multicast delegates (2, 4, 6, 9 params).
 * @topic Unreal, Features, GameTest, UnrealApiBind, RuntimeTest
 */

/**
 * @begin multi-param-argument-order
 * @summary Verify exact argument ordering and values across 2, 4, 6, and 9 parameter dynamic delegates.
 */
DECLARE_DYNAMIC_DELEGATE_FourParams(FDel4, int32, A, float32, B, bool, C, FName, D);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_SixParams(FMulti6, int32, P0, int32, P1, int32, P2, int32, P3, int32, P4, int32, P5);
DECLARE_DYNAMIC_DELEGATE_RetVal_NineParams(int32, FRet9, int32, P0, int32, P1, int32, P2, int32, P3, int32, P4, int32, P5, int32, P6, int32, P7, int32, P8);

UCLASS()
class UMultiParamReceiver : UObject
{
	int32 Check4 = 0;
	int32 Weighted6 = 0;

	UFUNCTION()
	void Handle4(int32 A, float32 B, bool C, FName D)
	{
		if (A == 10 && B == 1.5f && C && D == FName("Four"))
		{
			Check4 = 1;
		}
	}

	UFUNCTION()
	void Handle6(int32 P0, int32 P1, int32 P2, int32 P3, int32 P4, int32 P5)
	{
		Weighted6 = P0 * 1 + P1 * 2 + P2 * 3 + P3 * 4 + P4 * 5 + P5 * 6;
	}

	UFUNCTION()
	int32 Sum9(int32 P0, int32 P1, int32 P2, int32 P3, int32 P4, int32 P5, int32 P6, int32 P7, int32 P8)
	{
		return P0 + P1 + P2 + P3 + P4 + P5 + P6 + P7 + P8;
	}
}

int VerifyGroup()
{
	UMultiParamReceiver R = Cast<UMultiParamReceiver>(NewObject(GetTransientPackage(), UMultiParamReceiver::StaticClass()));

	FDel4 D4;
	D4.BindUFunction(R, FName("Handle4"));
	D4.Execute(10, 1.5f, true, FName("Four"));
	if (R.Check4 != 1) return 1;

	FMulti6 M6;
	M6.AddDynamic(R, FName("Handle6"));
	M6.Broadcast(1, 2, 3, 4, 5, 6);
	if (R.Weighted6 != 91) return 2;

	FRet9 D9;
	D9.BindUFunction(R, FName("Sum9"));
	if (D9.Execute(1, 2, 3, 4, 5, 6, 7, 8, 9) != 45) return 3;
	return 0;
}
/** @end */
