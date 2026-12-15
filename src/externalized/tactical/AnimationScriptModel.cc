#include "AnimationScriptModel.h"

#include "Animation_Control.h"
#include "Exceptions.h"

#include <string_theory/format>

#include <cstdlib>


namespace
{
	constexpr uint16_t END_CODE     = 999;
	constexpr uint16_t MAX_FRAME    = 398;
	constexpr uint16_t FIRST_LOOP   = 501;
	constexpr uint16_t LAST_LOOP    = 598;

	bool IsActionCode(unsigned const code)
	{
		return (400 <= code && code <= 499) || (700 <= code && code <= 799);
	}
}


std::map<ST::string, uint16_t> AnimationScriptModel::deserializeCodes(JsonValue const& json)
{
	std::map<ST::string, uint16_t> codes;
	std::map<uint16_t, ST::string> names;
	for (JsonValue const& element : json.toObject()["codes"].toVec())
	{
		JsonObject const obj  = element.toObject();
		unsigned   const code = obj.GetUInt("code");
		ST::string const name = obj.GetString("name");
		if (!IsActionCode(code) || code == ANI_CODE_GOTO_STATE)
		{
			throw DataError(ST::format("animation-script-codes.json: `{}` has the code {}, an action code must be 400-499 or 700-799 and not {} (the goto)",
				name, code, ANI_CODE_GOTO_STATE));
		}
		if (name == "END" || name.starts_with("CODE_"))
		{
			throw DataError(ST::format("animation-script-codes.json: the name `{}` (code {}) is reserved", name, code));
		}
		if (codes.count(name) || names.count(code))
		{
			throw DataError(ST::format("animation-script-codes.json: the name `{}` or the code {} is there twice", name, code));
		}
		codes[name] = static_cast<uint16_t>(code);
		names[static_cast<uint16_t>(code)] = name;
	}
	return codes;
}


std::vector<std::vector<uint16_t>> AnimationScriptModel::deserialize(JsonValue const& json,
	std::map<ST::string, uint16_t> const& codes,
	std::vector<ST::string> const& stateNames, size_t const maxCodes)
{
	std::map<ST::string, uint16_t> states;
	for (size_t i = 0; i < stateNames.size(); ++i) states[stateNames[i]] = static_cast<uint16_t>(i);

	std::vector<std::vector<uint16_t>> scripts(stateNames.size());
	JsonObject const obj = json.toObject();
	for (ST::string const& stateName : obj.keys())
	{
		auto const state = states.find(stateName);
		if (state == states.end())
		{
			throw DataError(ST::format("animation-scripts.json: unknown state `{}`", stateName));
		}

		std::vector<uint16_t>& out = scripts[state->second];
		std::vector<JsonValue> const items = obj[stateName.c_str()].toVec();

		// the code position of each item: a goto to a state from 299 on takes two
		// codes, so a loop's item position may differ from its code position
		auto const isLongGoto = [&](JsonValue const& item)
		{
			if (!item.isObject()) return false;
			JsonObject const jump = item.toObject();
			if (!jump.has("goto")) return false;
			auto const target = states.find(jump.GetString("goto"));
			return target != states.end() && target->second >= 299;
		};
		std::vector<size_t> codePos;
		for (size_t pos = 0, at = 0; pos < items.size(); ++pos)
		{
			codePos.push_back(at);
			at += isLongGoto(items[pos]) ? 2 : 1;
		}

		for (size_t pos = 0; pos < items.size(); ++pos)
		{
			JsonValue const& item = items[pos];
			auto const fail = [&](ST::string const& what)
			{
				return DataError(ST::format("animation-scripts.json: {}, item {}: {}", stateName, pos, what));
			};

			if (item.isInt())
			{
				int const frame = item.toInt();
				if (frame < 1 || frame > MAX_FRAME)
				{
					throw fail(ST::format("the frame {} is not 1-{}", frame, MAX_FRAME));
				}
				out.push_back(static_cast<uint16_t>(frame));
			}
			else if (item.isString())
			{
				ST::string const name = item.toString();
				if (name == "END")
				{
					out.push_back(END_CODE);
				}
				else if (name.starts_with("CODE_"))
				{
					char* end = nullptr;
					char const* const digits = name.c_str() + 5;
					unsigned long const code = std::strtoul(digits, &end, 10);
					if (end == digits || *end != '\0' || !IsActionCode(code) || code == ANI_CODE_GOTO_STATE)
					{
						throw fail(ST::format("`{}` is not an action code (400-499, 700-799, not {})", name, ANI_CODE_GOTO_STATE));
					}
					out.push_back(static_cast<uint16_t>(code));
				}
				else
				{
					auto const code = codes.find(name);
					if (code == codes.end())
					{
						throw fail(ST::format("unknown action `{}` (animation-script-codes.json)", name));
					}
					out.push_back(code->second);
				}
			}
			else if (item.isObject())
			{
				JsonObject const jump = item.toObject();
				if (jump.has("loop"))
				{
					int const target = jump["loop"].toInt();
					if (target < 0 || static_cast<size_t>(target) >= items.size() ||
						FIRST_LOOP + codePos[target] > LAST_LOOP)
					{
						throw fail(ST::format("the loop to position {} is outside the script", target));
					}
					out.push_back(static_cast<uint16_t>(FIRST_LOOP + codePos[target]));
				}
				else
				{
					ST::string const targetName = jump.GetString("goto");
					auto const target = states.find(targetName);
					if (target == states.end())
					{
						throw fail(ST::format("goto to the unknown state `{}`", targetName));
					}
					uint16_t const s = target->second;
					if (s < 100)
					{
						out.push_back(600 + s);
					}
					else if (s < 299)
					{
						out.push_back(700 + s);
					}
					else
					{
						// the jump codes reach the states 0-298 only
						out.push_back(ANI_CODE_GOTO_STATE);
						out.push_back(s);
					}
				}
			}
			else
			{
				throw fail("an item must be a frame (number), an action (string) or a jump ({\"goto\": ...} / {\"loop\": ...})");
			}
		}

		// no end is added: many scripts of ja2bin.dat end with a jump or an
		// action that changes the state, without 999, and stay as they were
		if (out.size() > maxCodes)
		{
			throw DataError(ST::format("animation-scripts.json: {} has {} codes, at most {} (the end included)",
				stateName, out.size(), maxCodes));
		}
	}
	return scripts;
}


#ifdef WITH_UNITTESTS
#include "gtest/gtest.h"

namespace
{
	// 320 states S0..S319, the codes of the dictionary below
	std::vector<ST::string> TestStateNames()
	{
		std::vector<ST::string> names;
		for (int i = 0; i != 320; ++i) names.push_back(ST::format("S{}", i));
		return names;
	}

	std::map<ST::string, uint16_t> TestCodes()
	{
		return AnimationScriptModel::deserializeCodes(JsonValue::deserialize(
			R"({"codes": [{"code": 430, "name": "FIRE"}, {"code": 757, "name": "ATTACKER_BUSY"}]})"));
	}

	std::vector<std::vector<uint16_t>> Load(char const* const json)
	{
		return AnimationScriptModel::deserialize(JsonValue::deserialize(json), TestCodes(), TestStateNames(), 100);
	}
}

TEST(AnimationScriptModel, codes)
{
	// docs/animation-scripts-json-plan.md: frames, names, raw codes, end, jumps
	auto const s = Load(R"({
		"S1": ["ATTACKER_BUSY", 1, 398, "FIRE", "CODE_755", {"loop": 1}, "END"],
		"S2": [1, {"goto": "S0"}, {"goto": "S99"}, {"goto": "S100"}, {"goto": "S298"}],
		"S3": [2, {"goto": "S299"}, 3, {"loop": 2}],
		"S4": [4, {"goto": "S318"}]
	})");
	ASSERT_EQ(s.size(), 320u);
	EXPECT_TRUE(s[0].empty()); // no script
	EXPECT_EQ(s[1], (std::vector<uint16_t>{ 757, 1, 398, 430, 755, 502, 999 }));
	// no end added
	EXPECT_EQ(s[2], (std::vector<uint16_t>{ 1, 600, 699, 800, 998 }));
	// a goto from 299 on: two codes; the loop to item 2 jumps to code 3
	EXPECT_EQ(s[3], (std::vector<uint16_t>{ 2, ANI_CODE_GOTO_STATE, 299, 3, 504 }));
	EXPECT_EQ(s[4], (std::vector<uint16_t>{ 4, ANI_CODE_GOTO_STATE, 318 }));
}

TEST(AnimationScriptModel, errors)
{
	EXPECT_THROW(Load(R"({"NOT_A_STATE": [1]})"), DataError);
	EXPECT_THROW(Load(R"({"S1": [0]})"), DataError);                 // frames 1-398
	EXPECT_THROW(Load(R"({"S1": [399]})"), DataError);
	EXPECT_THROW(Load(R"({"S1": ["NO_SUCH_ACTION"]})"), DataError);
	EXPECT_THROW(Load(R"({"S1": ["CODE_600"]})"), DataError);         // not an action code
	EXPECT_THROW(Load(R"({"S1": ["CODE_414"]})"), DataError);         // the goto's code
	EXPECT_THROW(Load(R"({"S1": ["CODE_4x"]})"), DataError);
	EXPECT_THROW(Load(R"({"S1": [1, {"loop": 2}]})"), DataError);     // outside the script
	EXPECT_THROW(Load(R"({"S1": [1, {"goto": "NOPE"}]})"), DataError);
	EXPECT_THROW(Load(R"({"S1": [1, true]})"), DataError);

	// at most 100 codes, a long goto counting two
	ST::string longScript = "{\"S1\": [";
	for (int i = 0; i != 99; ++i) longScript += "1, ";
	EXPECT_NO_THROW(Load((longScript + "\"END\"]}").c_str()));
	EXPECT_THROW(Load((longScript + "1, \"END\"]}").c_str()), DataError);
	EXPECT_THROW(Load((longScript + "{\"goto\": \"S300\"}]}").c_str()), DataError);

	// the dictionary: action ranges, the goto's code, reserved names, twice
	using AnimationScriptModel::deserializeCodes;
	EXPECT_THROW(deserializeCodes(JsonValue::deserialize(R"({"codes": [{"code": 600, "name": "X"}]})")), DataError);
	EXPECT_THROW(deserializeCodes(JsonValue::deserialize(R"({"codes": [{"code": 414, "name": "X"}]})")), DataError);
	EXPECT_THROW(deserializeCodes(JsonValue::deserialize(R"({"codes": [{"code": 430, "name": "END"}]})")), DataError);
	EXPECT_THROW(deserializeCodes(JsonValue::deserialize(R"({"codes": [{"code": 430, "name": "CODE_430"}]})")), DataError);
	EXPECT_THROW(deserializeCodes(JsonValue::deserialize(
		R"({"codes": [{"code": 430, "name": "A"}, {"code": 430, "name": "B"}]})")), DataError);
	EXPECT_THROW(deserializeCodes(JsonValue::deserialize(
		R"({"codes": [{"code": 430, "name": "A"}, {"code": 431, "name": "A"}]})")), DataError);
}

#endif
