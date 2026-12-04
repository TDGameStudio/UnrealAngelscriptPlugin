/**
 * @version v1
 * @summary Cross-cutting ReloadXCacheXImport orthogonal plane fixture 15.
 * @topic CrossCutting
 * @topic ReloadXCacheXImport
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReloadXCacheXImport_15.
 * @topic CrossCutting
 */
class UCC_75_ReloadXCac_15_Node : UObject
{
	UPROPERTY()
	int32 Factor = 75;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_75_ReloadXCac_15_V1() { return UCC_75_ReloadXCac_15_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for ReloadXCacheXImport_15.
 * @topic CrossCutting
 */
class UCC_75_ReloadXCac_15_Node : UObject
{
	UPROPERTY()
	int32 Factor = 85;
	UPROPERTY()
	int32 Offset = 15;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 Scaled = X * 2 + Factor + Extra;
		return Scaled;
	}
}
bool Verify_CC_75_ReloadXCac_15_V2() { return UCC_75_ReloadXCac_15_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for ReloadXCacheXImport_15.
 * @topic CrossCutting
 */
class UCC_75_ReloadXCac_15_Node : UObject
{
	UPROPERTY()
	int32 Factor = 95;
	UPROPERTY()
	int32 Offset = 16;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_75_ReloadXCac_15_V3() { return UCC_75_ReloadXCac_15_Node::StaticClass() != nullptr; }
/** @end */
