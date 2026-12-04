/**
 * @version v1
 * @summary Cross-cutting ReloadXCacheXImport orthogonal plane fixture 14.
 * @topic CrossCutting
 * @topic ReloadXCacheXImport
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReloadXCacheXImport_14.
 * @topic CrossCutting
 */
class UCC_74_ReloadXCac_14_Node : UObject
{
	UPROPERTY()
	int32 Factor = 74;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_74_ReloadXCac_14_V1() { return UCC_74_ReloadXCac_14_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for ReloadXCacheXImport_14.
 * @topic CrossCutting
 */
class UCC_74_ReloadXCac_14_Node : UObject
{
	UPROPERTY()
	int32 Factor = 84;
	UPROPERTY()
	int32 Offset = 14;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 Scaled = X * 2 + Factor + Extra;
		return Scaled;
	}
}
bool Verify_CC_74_ReloadXCac_14_V2() { return UCC_74_ReloadXCac_14_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for ReloadXCacheXImport_14.
 * @topic CrossCutting
 */
class UCC_74_ReloadXCac_14_Node : UObject
{
	UPROPERTY()
	int32 Factor = 94;
	UPROPERTY()
	int32 Offset = 15;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_74_ReloadXCac_14_V3() { return UCC_74_ReloadXCac_14_Node::StaticClass() != nullptr; }
/** @end */
