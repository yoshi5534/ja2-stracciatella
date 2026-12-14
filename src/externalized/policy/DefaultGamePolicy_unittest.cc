#include "gtest/gtest.h"

#include "DefaultGamePolicy.h"
#include "Json.h"

#include <array>

namespace
{
const char* const BASE = R"({"ai":{},"imp":{},"progress":{},"campaign":)";

DefaultGamePolicy Parse(const ST::string& campaign)
{
	return DefaultGamePolicy(JsonValue::deserialize(ST::string(BASE) + campaign + "}"));
}

std::array<bool, 15> Features(const DefaultGamePolicy& p)
{
	return {
		p.campaign_queen_ai, p.campaign_meanwhiles, p.campaign_arulco_events, p.campaign_terrorists,
		p.campaign_creatures, p.campaign_bloodcat_ambushes, p.campaign_prisoners, p.campaign_mine_income,
		p.campaign_town_loyalty, p.campaign_militia, p.campaign_bobby_ray, p.campaign_insurance,
		p.campaign_medical_deposits, p.campaign_equipment_shipment, p.campaign_helicopter
	};
}
}

TEST(DefaultGamePolicy, campaignFeaturesAreOnByDefault)
{
	for (bool on : Features(Parse("{}"))) EXPECT_TRUE(on);
	for (bool on : Features(Parse(R"({"features":{}})"))) EXPECT_TRUE(on);
}

TEST(DefaultGamePolicy, campaignFeaturesCanBeSwitchedOff)
{
	auto p = Parse(R"({"features":{"queen_ai":false}})");
	EXPECT_FALSE(p.campaign_queen_ai);
	auto f = Features(p);
	for (size_t i = 1; i < f.size(); ++i) EXPECT_TRUE(f[i]) << i;

	p = Parse(R"({"features":{"helicopter":false}})");
	EXPECT_FALSE(p.campaign_helicopter);
	f = Features(p);
	for (size_t i = 0; i + 1 < f.size(); ++i) EXPECT_TRUE(f[i]) << i;
}
