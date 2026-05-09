// File Modified by Dev
#pragma once
#include <string>
#include <algorithm>
#include <cctype>

namespace fre
{
	enum class Group
	{
		Beat,
		Miss,
		Meet,
		UNCLASSIFIED,   
		OUTLIER_HIGH,   // top 2% surprise
		OUTLIER_LOW    // bottom 2% surprise 
	};

	inline std::string toUpper(const std::string& s)
	{
		std::string result = s;
		for (char& c : result)
			c = std::toupper(c);
		return result;
	}

	inline Group stringToGroup(const std::string& s)
	{
		std::string up = toUpper(s);
		if (up == "BEAT") return Group::Beat;
		if (up == "MEET") return Group::Meet;
		if (up == "MISS") return Group::Miss;
		return Group::UNCLASSIFIED;
	}

	inline std::string groupToString(const Group& g)
	{
		if (g == Group::Beat) return "Beat";
		if (g == Group::Meet) return "Meet";
		if (g == Group::Miss) return "Miss";
		return "Unknown";
	}
} // namespace fre