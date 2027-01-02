#pragma once

#include "Json.h"

#include <string_theory/string>

#include <cstdint>
#include <vector>

// airfields.json: a sector where combat aeroplanes take off and land
// (docs/su-24m-fencer-pipeline-plan.md, section 5)
class AirfieldModel
{
public:
	AirfieldModel(uint8_t sectorId_, ST::string const& name_, bool repairs_);

	static AirfieldModel* deserialize(const JsonValue&);
	// std::runtime_error when a sector is there twice
	static void validateData(const std::vector<const AirfieldModel*>& models);

	uint8_t    sectorId;
	ST::string name;
	bool       repairs;
};
