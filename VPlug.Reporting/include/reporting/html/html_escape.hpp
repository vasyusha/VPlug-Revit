#pragma once

#include <string>
#include <string_view>

namespace vplug::reporting::html
{

std::string escape_html(std::string_view text);

}
