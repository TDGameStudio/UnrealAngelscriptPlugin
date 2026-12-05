/**
 * @version v1
 * @summary Benchmark 3: High-frequency FVector arithmetic, DotProduct, CrossProduct, and Size.
 * @topic Performance
 *
 * UnrealMath // Benchmark 3: High-frequency FVector arithmetic, DotProduct, CrossProduct, and Size.
 */
/**
 * @begin UnrealMath
 * @summary Benchmark 3: High-frequency FVector arithmetic, DotProduct, CrossProduct, and Size.
 * @topic Performance
 */
float64 Perf_VectorMath(int32 N)
{
	FVector A(1.0, 2.0, 3.0);
	FVector B(0.5, -1.25, 2.5);
	float64 Total = 0.0;
	for (int32 i = 0; i < N; ++i)
	{
		FVector Sum = A + B;
		FVector Diff = A - B;
		float64 Dot = Sum.DotProduct(Diff);
		FVector Cross = A.CrossProduct(B);
		Total += Dot + Cross.SizeSquared();
		A.X = A.X + 0.001;
		B.Y = B.Y - 0.0005;
	}
	return Total;
}
/** @end */
