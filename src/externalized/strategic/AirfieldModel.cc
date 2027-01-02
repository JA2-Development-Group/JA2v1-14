#include "AirfieldModel.h"
#include "JsonUtility.h"

#include <string_theory/format>

#include <set>
#include <stdexcept>


AirfieldModel::AirfieldModel(uint8_t const sectorId_, ST::string const& name_, bool const repairs_)
	: sectorId(sectorId_), name(name_), repairs(repairs_)
{
}


AirfieldModel* AirfieldModel::deserialize(const JsonValue& json)
{
	auto const obj = json.toObject();
	return new AirfieldModel(JsonUtility::parseSectorID(obj["sector"]), obj.GetString("name"), obj.getOptionalBool("repairs", true));
}


void AirfieldModel::validateData(const std::vector<const AirfieldModel*>& models)
{
	std::set<uint8_t> sectors;
	for (AirfieldModel const* const m : models)
	{
		if (!sectors.insert(m->sectorId).second)
		{
			throw std::runtime_error(ST::format("airfields.json: '{}' is in a sector that has an airfield already", m->name).to_std_string());
		}
	}
}
