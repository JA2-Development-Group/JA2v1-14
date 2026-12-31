#pragma once

#include "JA2Types.h"
#include "Json.h"

class NpcActionParamsModel
{
public:
	NpcActionParamsModel(const uint16_t actionCode_, const GridNo gridNo_, const int32_t amount_);

	GridNo getGridNo(const GridNo defaultValue) const;
	int32_t getAmount(const int32_t defaultValue) const;

	static NpcActionParamsModel* deserialize(const JsonValue& obj);
	static const NpcActionParamsModel empty; // an empty instance that always return given defaults

	const uint16_t actionCode;

protected:
	const GridNo gridNo;
	const int32_t amount;
};
