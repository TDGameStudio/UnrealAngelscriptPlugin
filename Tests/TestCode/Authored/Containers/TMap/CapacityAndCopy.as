/**
 * @summary Pure value TMap empty construction and copy assignment tests.
 * @topic Containers, TMap, GameHost, Positive, JIT, CapacityAndCopy, IsolatedEngine
 */

/**
 * @begin EmptyConstruction
 * @summary Default-constructed TMaps start empty across pure value types.
 */
bool EmptyConstruction()
{
	TMap<FName, int32> Map;
	TMap<FString, int32> StringMap;
	TMap<FName, FString> NameToString;
	return Map.IsEmpty() && Map.Num() == 0
		&& StringMap.IsEmpty() && NameToString.IsEmpty();
}

bool EmptyConstructionBool()
{
	TMap<int, bool> Map;
	return Map.IsEmpty() && Map.Num() == 0;
}

bool EmptyConstructionFName()
{
	TMap<FName, int> Map;
	return Map.IsEmpty() && Map.Num() == 0;
}

bool EmptyConstructionFString()
{
	TMap<FString, int> Map;
	return Map.IsEmpty() && Map.Num() == 0;
}

bool EmptyConstructionFVector()
{
	TMap<int, FVector> Map;
	return Map.IsEmpty() && Map.Num() == 0;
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
 * @begin CopyAssign
 * @summary Copy assignment duplicates map entries independently across pure value types.
 */
bool CopyAssign()
{
	TMap<FName, int32> Other;
	Other.Add(FName("Alpha"), 1);
	TMap<FName, int32> Map;
	Map = Other;
	bool bCopied = Map.Num() == 1 && Map.Contains(FName("Alpha")) && Map[FName("Alpha")] == 1;
	Other.Add(FName("Beta"), 2);
	bool bCopyIndependent = !Map.Contains(FName("Beta")) && Map.Num() == 1 && Other.Num() == 2;
	TMap<FString, int32> StringOther;
	StringOther.Add("Key", 7);
	TMap<FString, int32> StringMap;
	StringMap = StringOther;
	return bCopied && bCopyIndependent
		&& StringMap.Num() == 1 && StringMap.Contains("Key") && StringMap["Key"] == 7;
}

bool CopyAssignBool()
{
	TMap<int, bool> Other;
	Other.Add(1, true);
	TMap<int, bool> Map;
	Map = Other;
	bool bCopied = Map.Num() == 1 && Map.Contains(1) && Map[1] == true;
	Other.Add(2, false);
	return bCopied && !Map.Contains(2) && Map.Num() == 1 && Other.Num() == 2;
}

bool CopyAssignFName()
{
	TMap<FName, int> Other;
	Other.Add(FName("Red"), 1);
	TMap<FName, int> Map;
	Map = Other;
	bool bCopied = Map.Num() == 1 && Map.Contains(FName("Red")) && Map[FName("Red")] == 1;
	Other.Add(FName("Green"), 2);
	return bCopied && !Map.Contains(FName("Green")) && Map.Num() == 1 && Other.Num() == 2;
}

bool CopyAssignFString()
{
	TMap<FString, int> Other;
	Other.Add("alpha", 100);
	TMap<FString, int> Map;
	Map = Other;
	bool bCopied = Map.Num() == 1 && Map.Contains("alpha") && Map["alpha"] == 100;
	Other.Add("beta", 200);
	return bCopied && !Map.Contains("beta") && Map.Num() == 1 && Other.Num() == 2;
}

bool CopyAssignFVector()
{
	TMap<int, FVector> Other;
	Other.Add(1, FVector(1.0f, 0.0f, 0.0f));
	TMap<int, FVector> Map;
	Map = Other;
	bool bCopied = Map.Num() == 1 && Map.Contains(1) && Map[1].Equals(FVector(1.0f, 0.0f, 0.0f));
	Other.Add(2, FVector(0.0f, 1.0f, 0.0f));
	return bCopied && !Map.Contains(2) && Map.Num() == 1 && Other.Num() == 2;
}

void FillByCopyAssign(TMap<int, int>& Result)
{
	TMap<int, int> Source;
	Source.Add(10, 100);
	Source.Add(20, 200);
	Source.Add(30, 300);
	Result = Source;
}

void FillByCopyAssignBool(TMap<int, bool>& Result)
{
	TMap<int, bool> Source;
	Source.Add(1, true);
	Source.Add(2, false);
	Source.Add(3, true);
	Result = Source;
}

void FillByCopyAssignFName(TMap<FName, int>& Result)
{
	TMap<FName, int> Source;
	Source.Add(FName("Red"), 1);
	Source.Add(FName("Green"), 2);
	Source.Add(FName("Blue"), 3);
	Result = Source;
}

void FillByCopyAssignFString(TMap<FString, int>& Result)
{
	TMap<FString, int> Source;
	Source.Add("alpha", 100);
	Source.Add("beta", 200);
	Source.Add("gamma", 300);
	Result = Source;
}

void FillByCopyAssignFVector(TMap<int, FVector>& Result)
{
	TMap<int, FVector> Source;
	Source.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Source.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Source.Add(3, FVector(0.0f, 0.0f, 1.0f));
	Result = Source;
}

void MutateCopyAssign(TMap<int, int>& Values)
{
	TMap<int, int> Source;
	Source.Add(10, 100);
	Source.Add(20, 200);
	Source.Add(30, 300);
	Values = Source;
}

void MutateCopyAssignBool(TMap<int, bool>& Values)
{
	TMap<int, bool> Source;
	Source.Add(1, true);
	Source.Add(2, false);
	Source.Add(3, true);
	Values = Source;
}

void MutateCopyAssignFName(TMap<FName, int>& Values)
{
	TMap<FName, int> Source;
	Source.Add(FName("Red"), 1);
	Source.Add(FName("Green"), 2);
	Source.Add(FName("Blue"), 3);
	Values = Source;
}

void MutateCopyAssignFString(TMap<FString, int>& Values)
{
	TMap<FString, int> Source;
	Source.Add("alpha", 100);
	Source.Add("beta", 200);
	Source.Add("gamma", 300);
	Values = Source;
}

void MutateCopyAssignFVector(TMap<int, FVector>& Values)
{
	TMap<int, FVector> Source;
	Source.Add(1, FVector(1.0f, 0.0f, 0.0f));
	Source.Add(2, FVector(0.0f, 1.0f, 0.0f));
	Source.Add(3, FVector(0.0f, 0.0f, 1.0f));
	Values = Source;
}

bool ReadCopyAssign(const TMap<int, int>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(10) && Values.Contains(20) && Values.Contains(30)
		&& Values[10] == 100 && Values[20] == 200 && Values[30] == 300;
}

bool ReadCopyAssignBool(const TMap<int, bool>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(1) && Values.Contains(2) && Values.Contains(3)
		&& Values[1] == true && Values[2] == false && Values[3] == true;
}

bool ReadCopyAssignFName(const TMap<FName, int>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(FName("Red")) && Values.Contains(FName("Green")) && Values.Contains(FName("Blue"))
		&& Values[FName("Red")] == 1 && Values[FName("Green")] == 2 && Values[FName("Blue")] == 3;
}

bool ReadCopyAssignFString(const TMap<FString, int>& Values)
{
	return Values.Num() == 3
		&& Values.Contains("alpha") && Values.Contains("beta") && Values.Contains("gamma")
		&& Values["alpha"] == 100 && Values["beta"] == 200 && Values["gamma"] == 300;
}

bool ReadCopyAssignFVector(const TMap<int, FVector>& Values)
{
	return Values.Num() == 3
		&& Values.Contains(1) && Values.Contains(2) && Values.Contains(3)
		&& Values[1].Equals(FVector(1.0f, 0.0f, 0.0f))
		&& Values[2].Equals(FVector(0.0f, 1.0f, 0.0f))
		&& Values[3].Equals(FVector(0.0f, 0.0f, 1.0f));
}

bool Verify_CopyAssign()
{
	if (!CopyAssign()) return false;
	if (!CopyAssignBool()) return false;
	if (!CopyAssignFName()) return false;
	if (!CopyAssignFString()) return false;
	if (!CopyAssignFVector()) return false;
	TMap<int, int> Map_CopyAssign;
	FillByCopyAssign(Map_CopyAssign);
	if (!ReadCopyAssign(Map_CopyAssign)) return false;
	MutateCopyAssign(Map_CopyAssign);
	TMap<int, bool> Map_CopyAssignBool;
	FillByCopyAssignBool(Map_CopyAssignBool);
	if (!ReadCopyAssignBool(Map_CopyAssignBool)) return false;
	MutateCopyAssignBool(Map_CopyAssignBool);
	TMap<FName, int> Map_CopyAssignFName;
	FillByCopyAssignFName(Map_CopyAssignFName);
	if (!ReadCopyAssignFName(Map_CopyAssignFName)) return false;
	MutateCopyAssignFName(Map_CopyAssignFName);
	TMap<FString, int> Map_CopyAssignFString;
	FillByCopyAssignFString(Map_CopyAssignFString);
	if (!ReadCopyAssignFString(Map_CopyAssignFString)) return false;
	MutateCopyAssignFString(Map_CopyAssignFString);
	TMap<int, FVector> Map_CopyAssignFVector;
	FillByCopyAssignFVector(Map_CopyAssignFVector);
	if (!ReadCopyAssignFVector(Map_CopyAssignFVector)) return false;
	MutateCopyAssignFVector(Map_CopyAssignFVector);
	return true;
}
/** @end */
