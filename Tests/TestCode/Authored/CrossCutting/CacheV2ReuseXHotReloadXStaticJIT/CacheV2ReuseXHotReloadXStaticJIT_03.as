/**
 * @version v1
 * @summary Cross-cutting CacheV2ReuseXHotReloadXStaticJIT orthogonal plane fixture 03.
 * @topic CrossCutting
 * @topic CacheV2ReuseXHotReloadXStaticJIT
 */
/**
 * @begin v1-base
 * @summary Baseline cross-cutting fixture for CacheV2ReuseXHotReloadXStaticJIT_03.
 * @topic CrossCutting
 */
class UCC_138_CacheV2Reu_03_Node : UObject
{
	UPROPERTY()
	int32 Factor = 138;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 2 + Factor;
		return Scaled;
	}
}
bool Verify_CC_138_CacheV2Reu_03_V1() { return UCC_138_CacheV2Reu_03_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v2-evolved
 * @parent v1-base
 * @summary First cross-plane evolution step for CacheV2ReuseXHotReloadXStaticJIT_03.
 * @topic CrossCutting
 */
class UCC_138_CacheV2Reu_03_Node : UObject
{
	UPROPERTY()
	int32 Factor = 148;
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
bool Verify_CC_138_CacheV2Reu_03_V2() { return UCC_138_CacheV2Reu_03_Node::StaticClass() != nullptr; }
/** @end */
/**
 * @begin v3-converged
 * @parent v2-evolved
 * @summary Second cross-plane convergence step for CacheV2ReuseXHotReloadXStaticJIT_03.
 * @topic CrossCutting
 */
class UCC_138_CacheV2Reu_03_Node : UObject
{
	UPROPERTY()
	int32 Factor = 158;
	UPROPERTY()
	int32 Offset = 4;
	UFUNCTION()
	int32 Compute(int32 X) const
	{
		int32 Scaled = X * 3 + Factor + Offset;
		return Scaled;
	}
}
bool Verify_CC_138_CacheV2Reu_03_V3() { return UCC_138_CacheV2Reu_03_Node::StaticClass() != nullptr; }
/** @end */
