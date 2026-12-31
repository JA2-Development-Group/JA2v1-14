#include "FactParamsModel.h"

#include "Logger.h"
#include <string_theory/format>

FactParamsModel::FactParamsModel(const Fact fact_, const GridNo gridNo_)
	: fact(fact_), gridNo(gridNo_) {}

GridNo FactParamsModel::getGridNo(const GridNo defaultValue) const
{
	if (gridNo <= 0)
	{
		SLOGW("Falling back to default gridNo for FACT #{}. Param values should always be defined in JSON.", fact);
		return defaultValue;
	}
	return gridNo;
}

FactParamsModel* FactParamsModel::deserialize(const JsonValue& json)
{
	auto obj = json.toObject();
	Fact fact = static_cast<Fact>(obj.GetInt("fact"));
	GridNo gridNo = obj.getOptionalInt("gridNo", 0);
	return new FactParamsModel(fact, gridNo);
}

const FactParamsModel FactParamsModel::empty = { FACT_NONE, 0 };
