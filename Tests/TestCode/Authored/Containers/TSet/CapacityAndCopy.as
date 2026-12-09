/**
 * @summary Pure value TSet empty construction, Empty(Slack), and CopyAssign tests.
 * @topic Containers, TSet, GameHost, Positive, JIT, CapacityAndCopy, IsolatedEngine
 */

/**
 * @begin EmptyConstruction
 * @summary Default-constructed TSets start empty across pure value types.
 */
bool EmptyConstruction()
{
	TSet<int32> Values;
	return Values.IsEmpty() && Values.Num() == 0;
}

bool EmptyConstructionBool()
{
	TSet<bool> Values;
	return Values.IsEmpty() && Values.Num() == 0;
}

bool EmptyConstructionFName()
{
	TSet<FName> Names;
	return Names.IsEmpty() && Names.Num() == 0;
}

bool EmptyConstructionFString()
{
	TSet<FString> Values;
	return Values.IsEmpty() && Values.Num() == 0;
}

bool EmptyConstructionFVector()
{
	TSet<FVector> Values;
	return Values.IsEmpty() && Values.Num() == 0;
}

bool Verify_EmptyConstruction()
{
	if (!EmptyConstruction()) return false;
	if (!EmptyConstructionBool()) return false;
	if (!EmptyConstructionFName()) return false;
	if (!EmptyConstructionFString()) return false;
	if (!EmptyConstructionFVector()) return false;
	return true;
}
/** @end */

/**
 * @begin EmptyReservedSlack
 * @summary Empty with expected slack clears elements and reserves capacity.
 */
bool EmptyReservedSlack()
{
	TSet<int32> Values;
	Values.Add(1);
	Values.Add(2);
	Values.Empty(4);
	bool bCleared = Values.IsEmpty() && Values.Num() == 0;
	Values.Add(3);
	return bCleared && Values.Num() == 1 && Values.Contains(3) && !Values.Contains(1);
}

bool Verify_EmptyReservedSlack()
{
	if (!EmptyReservedSlack()) return false;
	return true;
}
/** @end */

/**
 * @begin CopyAssign
 * @summary Copy assignment duplicates set membership independently across pure value types.
 */
bool CopyAssign()
{
	TSet<int32> Other;
	Other.Add(1);
	Other.Add(2);
	TSet<int32> Values;
	Values = Other;
	Other.Add(3);
	return Values.Num() == 2
		&& Values.Contains(1)
		&& Values.Contains(2)
		&& !Values.Contains(3)
		&& Other.Num() == 3;
}

bool CopyAssignBool()
{
	TSet<bool> Other;
	Other.Add(true);
	Other.Add(false);
	TSet<bool> Values;
	Values.Add(true);
	Values = Other;
	return Values.Num() == 2
		&& Values.Contains(true)
		&& Values.Contains(false)
		&& Other.Num() == 2;
}

bool CopyAssignFName()
{
	TSet<FName> Other;
	Other.Add(FName("Red"));
	Other.Add(FName("Green"));
	TSet<FName> Values;
	Values = Other;
	Other.Add(FName("Blue"));
	return Values.Num() == 2
		&& Values.Contains(FName("Red"))
		&& Values.Contains(FName("Green"))
		&& !Values.Contains(FName("Blue"))
		&& Other.Num() == 3;
}

bool CopyAssignFString()
{
	TSet<FString> Other;
	Other.Add("alpha");
	Other.Add("beta");
	TSet<FString> Values;
	Values = Other;
	Other.Add("gamma");
	return Values.Num() == 2
		&& Values.Contains("alpha")
		&& Values.Contains("beta")
		&& !Values.Contains("gamma")
		&& Other.Num() == 3;
}

bool CopyAssignFVector()
{
	TSet<FVector> Other;
	Other.Add(FVector(1.0f, 0.0f, 0.0f));
	Other.Add(FVector(0.0f, 1.0f, 0.0f));
	TSet<FVector> Values;
	Values = Other;
	Other.Add(FVector(0.0f, 0.0f, 1.0f));
	return Values.Num() == 2
		&& Values.Contains(FVector(1.0f, 0.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 1.0f, 0.0f))
		&& !Values.Contains(FVector(0.0f, 0.0f, 1.0f))
		&& Other.Num() == 3;
}

void FillByCopyAssign(TSet<int32>& Result)
{
	TSet<int32> Source;
	Source.Add(1);
	Source.Add(2);
	Result = Source;
}

void FillByCopyAssignBool(TSet<bool>& Result)
{
	TSet<bool> Source;
	Source.Add(true);
	Source.Add(false);
	Result = Source;
}

void FillByCopyAssignFName(TSet<FName>& Result)
{
	TSet<FName> Source;
	Source.Add(FName("Red"));
	Source.Add(FName("Green"));
	Result = Source;
}

void FillByCopyAssignFString(TSet<FString>& Result)
{
	TSet<FString> Source;
	Source.Add("alpha");
	Source.Add("beta");
	Result = Source;
}

void FillByCopyAssignFVector(TSet<FVector>& Result)
{
	TSet<FVector> Source;
	Source.Add(FVector(1.0f, 0.0f, 0.0f));
	Source.Add(FVector(0.0f, 1.0f, 0.0f));
	Result = Source;
}

void MutateCopyAssign(TSet<int32>& Values)
{
	TSet<int32> Source;
	Source.Add(1);
	Source.Add(2);
	Values = Source;
}

void MutateCopyAssignBool(TSet<bool>& Values)
{
	TSet<bool> Source;
	Source.Add(true);
	Source.Add(false);
	Values = Source;
}

void MutateCopyAssignFName(TSet<FName>& Values)
{
	TSet<FName> Source;
	Source.Add(FName("Red"));
	Source.Add(FName("Green"));
	Values = Source;
}

void MutateCopyAssignFString(TSet<FString>& Values)
{
	TSet<FString> Source;
	Source.Add("alpha");
	Source.Add("beta");
	Values = Source;
}

void MutateCopyAssignFVector(TSet<FVector>& Values)
{
	TSet<FVector> Source;
	Source.Add(FVector(1.0f, 0.0f, 0.0f));
	Source.Add(FVector(0.0f, 1.0f, 0.0f));
	Values = Source;
}

bool ReadCopyAssign(const TSet<int32>& Values)
{
	return Values.Num() == 2 && Values.Contains(1) && Values.Contains(2);
}

bool ReadCopyAssignBool(const TSet<bool>& Values)
{
	return Values.Num() == 2 && Values.Contains(true) && Values.Contains(false);
}

bool ReadCopyAssignFName(const TSet<FName>& Values)
{
	return Values.Num() == 2 && Values.Contains(FName("Red")) && Values.Contains(FName("Green"));
}

bool ReadCopyAssignFString(const TSet<FString>& Values)
{
	return Values.Num() == 2 && Values.Contains("alpha") && Values.Contains("beta");
}

bool ReadCopyAssignFVector(const TSet<FVector>& Values)
{
	return Values.Num() == 2
		&& Values.Contains(FVector(1.0f, 0.0f, 0.0f))
		&& Values.Contains(FVector(0.0f, 1.0f, 0.0f));
}

bool Verify_CopyAssign()
{
	if (!CopyAssign()) return false;
	if (!CopyAssignBool()) return false;
	if (!CopyAssignFName()) return false;
	if (!CopyAssignFString()) return false;
	if (!CopyAssignFVector()) return false;
	TSet<int32> Set_CopyAssign;
	FillByCopyAssign(Set_CopyAssign);
	if (!ReadCopyAssign(Set_CopyAssign)) return false;
	MutateCopyAssign(Set_CopyAssign);
	TSet<bool> Set_CopyAssignBool;
	FillByCopyAssignBool(Set_CopyAssignBool);
	if (!ReadCopyAssignBool(Set_CopyAssignBool)) return false;
	MutateCopyAssignBool(Set_CopyAssignBool);
	TSet<FName> Set_CopyAssignFName;
	FillByCopyAssignFName(Set_CopyAssignFName);
	if (!ReadCopyAssignFName(Set_CopyAssignFName)) return false;
	MutateCopyAssignFName(Set_CopyAssignFName);
	TSet<FString> Set_CopyAssignFString;
	FillByCopyAssignFString(Set_CopyAssignFString);
	if (!ReadCopyAssignFString(Set_CopyAssignFString)) return false;
	MutateCopyAssignFString(Set_CopyAssignFString);
	TSet<FVector> Set_CopyAssignFVector;
	FillByCopyAssignFVector(Set_CopyAssignFVector);
	if (!ReadCopyAssignFVector(Set_CopyAssignFVector)) return false;
	MutateCopyAssignFVector(Set_CopyAssignFVector);
	return true;
}
/** @end */
