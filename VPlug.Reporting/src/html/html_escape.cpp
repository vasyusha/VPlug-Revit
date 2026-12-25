#include "../../include/reporting/html/html_escape.hpp"

namespace vplug::reporting::html
{

std::string escape_html(std::string_view text)
{
	std::string result;
	result.reserve(text.size());

	for(const auto& c : text)
	{
		switch(c)
		{
			case '&' : result += "&amp;";
				break;
			case '<' : result += "&lt;";
				break;
			case '>' : result += "&gt;";
				break;
			case '"' : result += "&quot;";
				break;
			case '\'' : result += "&#39;";
				break;
			default : result.push_back(c);
				break;
		}
	}

	return result;
}

}
