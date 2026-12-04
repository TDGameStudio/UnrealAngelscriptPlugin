/**
 * @version v1
 * @summary Cross-cutting CacheV2ReuseXHotReloadXStaticJIT orthogonal plane fixture 01.
 * @topic CrossCutting
 * @topic CacheV2ReuseXHotReloadXStaticJIT
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for CacheV2ReuseXHotReloadXStaticJIT_01.
 * @topic CrossCutting
 */
class UCC_136_CacheV2Reu_01_Node : UObject
{
	UPROPERTY()
	int32 Factor = 136;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_136_CacheV2Reu_01_V1() { return UCC_136_CacheV2Reu_01_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for CacheV2ReuseXHotReloadXStaticJIT_01.
 * @topic CrossCutting
 */
class UCC_136_CacheV2Reu_01_Node : UObject
{
	UPROPERTY()
	int32 Factor = 146;
	UPROPERTY()
	int32 Offset = 1;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Extra = Offset * 3;
		int32 Scaled = X * 2 + Factor + Extra;
		return Scaled;
	}
}
bool Verify_CC_136_CacheV2Reu_01_V2() { return UCC_136_CacheV2Reu_01_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for CacheV2ReuseXHotReloadXStaticJIT_01.
 * @topic CrossCutting
 */
class UCC_136_CacheV2Reu_01_Node : UObject
{
	UPROPERTY()
	int32 Factor = 156;
	UPROPERTY()
	int32 Offset = 2;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_136_CacheV2Reu_01_V3() { return UCC_136_CacheV2Reu_01_Node::StaticClass() != nullptr; }
/** @end */
