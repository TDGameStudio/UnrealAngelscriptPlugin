/**
 * @version v1
 * @summary Cross-cutting ReloadXDebug orthogonal plane fixture 18.
 * @topic CrossCutting
 * @topic ReloadXDebug
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReloadXDebug_18.
 * @topic CrossCutting
 */
class UCC_58_ReloadXDeb_18_Node : UObject
{
	UPROPERTY()
	int32 Factor = 58;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_58_ReloadXDeb_18_V1() { return UCC_58_ReloadXDeb_18_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for ReloadXDebug_18.
 * @topic CrossCutting
 */
class UCC_58_ReloadXDeb_18_Node : UObject
{
	UPROPERTY()
	int32 Factor = 68;
	UPROPERTY()
	int32 Offset = 18;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 2 + Factor + Extra/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_58_ReloadXDeb_18_V2() { return UCC_58_ReloadXDeb_18_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for ReloadXDebug_18.
 * @topic CrossCutting
 */
class UCC_58_ReloadXDeb_18_Node : UObject
{
	UPROPERTY()
	int32 Factor = 78;
	UPROPERTY()
	int32 Offset = 19;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 /** @breakpoint bp_main */Scaled = /** @range-begin cc_span */X * 3 + Factor + Offset/** @range-end cc_span */;
		return /** @point pt_eval */Scaled;
	}
}
bool Verify_CC_58_ReloadXDeb_18_V3() { return UCC_58_ReloadXDeb_18_Node::StaticClass() != nullptr; }
/** @end */
