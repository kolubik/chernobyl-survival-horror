#pragma once
#include "UObject/Object.h"
struct FTableRowBase { virtual ~FTableRowBase() = default; };
class UDataTable : public UObject {
public:
	std::vector<std::shared_ptr<FTableRowBase>> Rows; template<class T> void AddStub(const T& R) { Rows.push_back(std::make_shared<T>(R)); }
	template<class T> void GetAllRows(const TCHAR*, TArray<T*>& Out) const { for (auto& R : Rows) if (T* X = dynamic_cast<T*>(R.get())) Out.Add(X); }
};
