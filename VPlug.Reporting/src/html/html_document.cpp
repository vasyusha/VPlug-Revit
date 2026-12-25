#include "../../include/reporting/html/html_document.hpp"

#include "../../generated/base_css.hpp"
#include "../../generated/table_filter_js.hpp"

namespace vplug::reporting::html
{

HtmlDocument::HtmlDocument(HtmlWriter& writer) : writer_(writer)
{
}

// CSS и JavaScript встроены при сборке. Передаём их как доверенный исходный код.
void HtmlDocument::write_styles()
{
    writer_.open_tag("style");
    writer_.raw(resources::base_css);
    writer_.newline();
    writer_.close_tag("style");
}

void HtmlDocument::write_scripts()
{
    writer_.open_tag("script");
    writer_.raw(resources::table_filter_js);
    writer_.newline();
    writer_.close_tag("script");
}

void HtmlDocument::begin(std::string_view title)
{
    writer_.line("<!DOCTYPE html>");
    writer_.open_tag("html", {{"lang", "ru"}});
    writer_.open_tag("head");
    writer_.void_tag("meta", {{"charset", "UTF-8"}});
    writer_.void_tag("meta", {{"name", "viewport"}, {"content", "width=device-width, initial-scale=1.0"}});
    writer_.element("title", title);
    write_styles();
    writer_.close_tag("head");

    // Структуру содержимого body определяет конкретный отчёт.
    writer_.open_tag("body");
}

void HtmlDocument::end()
{
    write_scripts();
    writer_.close_tag("body");
    writer_.close_tag("html");
}

}
