/**
 * @version v1
 * @summary Cross-cutting CacheV2ReuseXHotReloadXStaticJIT orthogonal plane fixture 05.
 * @topic CrossCutting
 * @topic CacheV2ReuseXHotReloadXStaticJIT
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for CacheV2ReuseXHotReloadXStaticJIT_05.
 * @topic CrossCutting
 */
class UCC_140_CacheV2Reu_05_Node : UObject
{
	UPROPERTY()
	int32 Factor = 140;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_140_CacheV2Reu_05_V1() { return UCC_140_CacheV2Reu_05_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for CacheV2ReuseXHotReloadXStaticJIT_05.
 * @topic CrossCutting
 */
class UCC_140_CacheV2Reu_05_Node : UObject
{
	UPROPERTY()
	int32 Factor = 150;
	UPROPERTY()
	int32 Offset = 5;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 Scaled = X * 2 + Factor + Extra;
		return Scaled;
	}
}
bool Verify_CC_140_CacheV2Reu_05_V2() { return UCC_140_CacheV2Reu_05_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for CacheV2ReuseXHotReloadXStaticJIT_05.
 * @topic CrossCutting
 */
class UCC_140_CacheV2Reu_05_Node : UObject
{
	UPROPERTY()
	int32 Factor = 160;
	UPROPERTY()
	int32 Offset = 6;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_140_CacheV2Reu_05_V3() { return UCC_140_CacheV2Reu_05_Node::StaticClass() != nullptr; }
/** @end */
