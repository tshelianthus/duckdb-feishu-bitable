#pragma once

#include "duckdb.hpp"
#include "duckdb/common/types/vector.hpp"

#ifndef FEISHU_DUCKDB_1_5
#include "duckdb/common/vector/list_vector.hpp"
#endif

namespace duckdb {
namespace feishu {

#ifdef FEISHU_DUCKDB_1_5
using ColumnName = string;
using NamedArguments = named_parameter_map_t;
#else
using ColumnName = Identifier;
using NamedArguments = named_argument_map_t;
#endif

inline const string &NameString(const string &name) {
	return name;
}

#ifndef FEISHU_DUCKDB_1_5
inline const string &NameString(const Identifier &name) {
	return name.GetIdentifierName();
}
#endif

template <class T>
T *MutableFlatData(Vector &vector) {
#ifdef FEISHU_DUCKDB_1_5
	return FlatVector::GetData<T>(vector);
#else
	return FlatVector::GetDataMutable<T>(vector);
#endif
}

inline ValidityMask &MutableFlatValidity(Vector &vector) {
#ifdef FEISHU_DUCKDB_1_5
	return FlatVector::Validity(vector);
#else
	return FlatVector::ValidityMutable(vector);
#endif
}

inline Vector &MutableListChild(Vector &vector) {
#ifdef FEISHU_DUCKDB_1_5
	return ListVector::GetEntry(vector);
#else
	return ListVector::GetChildMutable(vector);
#endif
}

inline void SetOutputSize(DataChunk &output, idx_t count) {
#ifdef FEISHU_DUCKDB_1_5
	output.SetCardinality(count);
#else
	output.SetCardinalityUnsafe(count);
#endif
}

} // namespace feishu
} // namespace duckdb
