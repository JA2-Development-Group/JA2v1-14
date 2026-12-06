#pragma once

#include "Json.h"

#include <string_theory/string>

#include <cstdint>
#include <map>
#include <vector>

// The animation scripts of the characters, animation-scripts.json with the
// action names of animation-script-codes.json (docs/animation-scripts-json-plan.md,
// stage 2; they replace BinaryData/ja2bin.dat). Each script becomes the codes the
// interpreter in Soldier_Ani.cc reads:
//
//   number 1-398          frame                1-398
//   "NAME"                action               its code (400-499, 700-799)
//   "CODE_<n>"            action without name  n (400-499, 700-799)
//   {"loop": n}           jump to position n   501 + n
//   {"goto": "STATE"}     go to another state  600 + state (0-99), 700 + state (100-298),
//                                              ANI_CODE_GOTO_STATE + state (299 and up)
//   "END"                 end                  999 (many scripts end with a jump or an
//                                              action changing the state instead)
//
// Every error (unknown state or action, a frame or jump out of range, a script
// too long) is a DataError naming the state and the position.
namespace AnimationScriptModel
{
	// animation-script-codes.json: action name -> code.
	std::map<ST::string, uint16_t> deserializeCodes(JsonValue const& json);

	// animation-scripts.json: the codes of every state, indexed by state;
	// stateNames[i] is the name of state i, a state without a script has no codes.
	// maxCodes: the most codes per script (MAX_FRAMES_PER_ANIM), the end included.
	std::vector<std::vector<uint16_t>> deserialize(JsonValue const& json,
		std::map<ST::string, uint16_t> const& codes,
		std::vector<ST::string> const& stateNames, size_t maxCodes);
}
