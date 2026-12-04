/**
 * @version v1
 * @summary Cross-cutting ReloadXCacheXImport orthogonal plane fixture 18.
 * @topic CrossCutting
 * @topic ReloadXCacheXImport
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReloadXCacheXImport_18.
 * @topic CrossCutting
 */
class UCC_78_ReloadXCac_18_Node : UObject
{
	UPROPERTY()
	int32 Factor = 78;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_78_ReloadXCac_18_V1() { return UCC_78_ReloadXCac_18_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for ReloadXCacheXImport_18.
 * @topic CrossCutting
 */
class UCC_78_ReloadXCac_18_Node : UObject
{
	UPROPERTY()
	int32 Factor = 88;
	UPROPERTY()
	int32 Offset = 18;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 Scaled = X * 2 + Factor + Extra;
		return Scaled;
	}
}
bool Verify_CC_78_ReloadXCac_18_V2() { return UCC_78_ReloadXCac_18_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for ReloadXCacheXImport_18.
 * @topic CrossCutting
 */
class UCC_78_ReloadXCac_18_Node : UObject
{
	UPROPERTY()
	int32 Factor = 98;
	UPROPERTY()
	int32 Offset = 19;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_78_ReloadXCac_18_V3() { return UCC_78_ReloadXCac_18_Node::StaticClass() != nullptr; }
/** @end */
