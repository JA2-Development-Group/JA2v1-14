#pragma once

#include "Facts.h"
#include "JA2Types.h"
#include "Json.h"

class FactParamsModel
{
public:
	FactParamsModel(const Fact fact_, const GridNo gridNo_);

	GridNo getGridNo(const GridNo defaultValue) const;

	static FactParamsModel* deserialize(const JsonValue& json);
	static const FactParamsModel empty; // an empty instance that always return given defaults

	const Fact fact;

protected:
	const GridNo gridNo;
};
