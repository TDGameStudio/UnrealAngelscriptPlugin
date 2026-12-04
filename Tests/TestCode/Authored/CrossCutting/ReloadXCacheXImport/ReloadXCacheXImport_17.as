/**
 * @version v1
 * @summary Cross-cutting ReloadXCacheXImport orthogonal plane fixture 17.
 * @topic CrossCutting
 * @topic ReloadXCacheXImport
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for ReloadXCacheXImport_17.
 * @topic CrossCutting
 */
class UCC_77_ReloadXCac_17_Node : UObject
{
	UPROPERTY()
	int32 Factor = 77;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_77_ReloadXCac_17_V1() { return UCC_77_ReloadXCac_17_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for ReloadXCacheXImport_17.
 * @topic CrossCutting
 */
class UCC_77_ReloadXCac_17_Node : UObject
{
	UPROPERTY()
	int32 Factor = 87;
	UPROPERTY()
	int32 Offset = 17;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 Scaled = X * 2 + Factor + Extra;
		return Scaled;
	}
}
bool Verify_CC_77_ReloadXCac_17_V2() { return UCC_77_ReloadXCac_17_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for ReloadXCacheXImport_17.
 * @topic CrossCutting
 */
class UCC_77_ReloadXCac_17_Node : UObject
{
	UPROPERTY()
	int32 Factor = 97;
	UPROPERTY()
	int32 Offset = 18;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_77_ReloadXCac_17_V3() { return UCC_77_ReloadXCac_17_Node::StaticClass() != nullptr; }
/** @end */
