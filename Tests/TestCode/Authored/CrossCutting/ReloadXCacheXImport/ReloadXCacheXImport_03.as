/**
 * @version v1
 * @summary Cross-cutting ReloadXCacheXImport orthogonal plane fixture 03.
 * @topic CrossCutting
 * @topic ReloadXCacheXImport
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReloadXCacheXImport_03.
 * @topic CrossCutting
 */
class UCC_63_ReloadXCac_03_Node : UObject
{
	UPROPERTY()
	int32 Factor = 63;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_63_ReloadXCac_03_V1() { return UCC_63_ReloadXCac_03_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for ReloadXCacheXImport_03.
 * @topic CrossCutting
 */
class UCC_63_ReloadXCac_03_Node : UObject
{
	UPROPERTY()
	int32 Factor = 73;
	UPROPERTY()
	int32 Offset = 3;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 Scaled = X * 2 + Factor + Extra;
		return Scaled;
	}
}
bool Verify_CC_63_ReloadXCac_03_V2() { return UCC_63_ReloadXCac_03_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for ReloadXCacheXImport_03.
 * @topic CrossCutting
 */
class UCC_63_ReloadXCac_03_Node : UObject
{
	UPROPERTY()
	int32 Factor = 83;
	UPROPERTY()
	int32 Offset = 4;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_63_ReloadXCac_03_V3() { return UCC_63_ReloadXCac_03_Node::StaticClass() != nullptr; }
/** @end */
