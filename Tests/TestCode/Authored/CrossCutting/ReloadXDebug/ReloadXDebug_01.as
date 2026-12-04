/**
 * @version v1
 * @summary Cross-cutting ReloadXDebug orthogonal plane fixture 01.
 * @topic CrossCutting
 * @topic ReloadXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReloadXDebug_01.
 * @topic CrossCutting
 */
class UCC_41_ReloadXDeb_01_Node : UObject
{
	UPROPERTY()
	int32 Factor = 41;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_41_ReloadXDeb_01_V1() { return UCC_41_ReloadXDeb_01_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for ReloadXDebug_01.
 * @topic CrossCutting
 */
class UCC_41_ReloadXDeb_01_Node : UObject
{
	UPROPERTY()
	int32 Factor = 51;
	UPROPERTY()
	int32 Offset = 1;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor + Extra/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_41_ReloadXDeb_01_V2() { return UCC_41_ReloadXDeb_01_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for ReloadXDebug_01.
 * @topic CrossCutting
 */
class UCC_41_ReloadXDeb_01_Node : UObject
{
	UPROPERTY()
	int32 Factor = 61;
	UPROPERTY()
	int32 Offset = 2;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 3 + Factor + Offset/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_41_ReloadXDeb_01_V3() { return UCC_41_ReloadXDeb_01_Node::StaticClass() != nullptr; }
/** @end */
