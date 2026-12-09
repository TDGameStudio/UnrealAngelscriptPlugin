/**
 * @summary Copy when the source slice runs past Source.Num throws Source array out of bounds.
 * @topic Containers, TArray, GameHost, RuntimeFail
 */

/**
 * @begin CopySourceOutOfBounds
 * @summary Copy when the source slice runs past Source.Num throws Source array out of bounds.
 */
void CopySourceOutOfBounds()
{
	TArray<int32> Source;
	Source.Add(10);
	TArray<int32> Dest;
	Dest.Add(0);
	Dest.Add(0);
	Dest.Copy(Source, 0, 2, 0);
}
/** @end */
