#include "../../include/reporting/html/html_components.hpp"

namespace vplug::reporting::html::components
{

void write_header(HtmlWriter& writer, HtmlWriter::Attributes attributes)
{
    writer.open_tag("header", attributes);
    writer.open_tag("div", {{"class", "brand"}});

    // Оставляем V и Plug в одной строке, чтобы браузер не вставил пробел в логотип.
    writer.line(R"(<span>V</span>Plug)");

    writer.close_tag("div");
    writer.close_tag("header");
}

}
