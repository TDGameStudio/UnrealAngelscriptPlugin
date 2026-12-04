/**
 * @version v1
 * @summary Cross-cutting ReloadXDebug orthogonal plane fixture 11.
 * @topic CrossCutting
 * @topic ReloadXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReloadXDebug_11.
 * @topic CrossCutting
 */
class UCC_51_ReloadXDeb_11_Node : UObject
{
	UPROPERTY()
	int32 Factor = 51;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_51_ReloadXDeb_11_V1() { return UCC_51_ReloadXDeb_11_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for ReloadXDebug_11.
 * @topic CrossCutting
 */
class UCC_51_ReloadXDeb_11_Node : UObject
{
	UPROPERTY()
	int32 Factor = 61;
	UPROPERTY()
	int32 Offset = 11;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor + Extra/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_51_ReloadXDeb_11_V2() { return UCC_51_ReloadXDeb_11_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for ReloadXDebug_11.
 * @topic CrossCutting
 */
class UCC_51_ReloadXDeb_11_Node : UObject
{
	UPROPERTY()
	int32 Factor = 71;
	UPROPERTY()
	int32 Offset = 12;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 3 + Factor + Offset/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_51_ReloadXDeb_11_V3() { return UCC_51_ReloadXDeb_11_Node::StaticClass() != nullptr; }
/** @end */
