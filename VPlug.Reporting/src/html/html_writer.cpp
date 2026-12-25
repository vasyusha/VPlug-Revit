#include "../../include/reporting/html/html_writer.hpp"
#include "../../include/reporting/html/html_escape.hpp"

#include <algorithm>
#include <stdexcept>

namespace vplug::reporting::html
{
namespace
{
// Имена вставляются в разметку напрямую. Разрешаем стандартные имена HTML,
// пользовательские теги, data-*, aria-* и имена с префиксом пространства имён.
bool valid_name(std::string_view name, bool tag)
{
    constexpr std::string_view letters = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ";
    constexpr std::string_view allowed = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-_.:";
    return !name.empty() && (!tag || letters.find(name.front()) != std::string_view::npos)
        && name.find_first_not_of(allowed) == std::string_view::npos;
}

// В HTML регистр имён не влияет на тип тега и уникальность атрибутов.
bool same_name(std::string_view left, std::string_view right)
{
    const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c; };
    return std::equal(left.begin(), left.end(), right.begin(), right.end(),
        [lower](char a, char b) { return lower(a) == lower(b); });
}

bool is_void_tag(std::string_view tag)
{
    for (auto name : {"area", "base", "br", "col", "embed", "hr", "img", "input",
                      "link", "meta", "source", "track", "wbr"})
        if (same_name(tag, name))
            return true;
    return false;
}
}

HtmlWriter::HtmlWriter(std::ostream& out) : out_(out)
{
}

void HtmlWriter::write_indent()
{
    for (std::size_t i = 0; i < tags_.size() + indent_; ++i)
        out_.put('\t');
}

void HtmlWriter::write_start(std::string_view tag, Attributes attributes, bool isVoid)
{
    // Проверяем весь список до записи, чтобы при ошибке не оставить половину тега.
    if (!valid_name(tag, true) || is_void_tag(tag) != isVoid)
        throw std::invalid_argument("Invalid HTML tag or wrong tag kind: " + std::string(tag));

    for (auto it = attributes.begin(); it != attributes.end(); ++it)
    {
        if (!valid_name(it->name, false))
            throw std::invalid_argument("Invalid HTML attribute: " + std::string(it->name));
        for (auto previous = attributes.begin(); previous != it; ++previous)
            if (same_name(previous->name, it->name))
                throw std::invalid_argument("Duplicate HTML attribute: " + std::string(it->name));
    }

    write_indent();
    out_ << '<' << tag;
    for (const auto& attribute : attributes)
    {
        out_ << ' ' << attribute.name;
        if (attribute.value)
        {
            out_ << "=\"";
            text(*attribute.value);
            out_ << '"';
        }
    }
    out_ << '>';
}

void HtmlWriter::open_tag(std::string_view tag, Attributes attributes)
{
    write_start(tag, attributes, false);
    newline();
    tags_.emplace_back(tag);
}

void HtmlWriter::close_tag(std::string_view tag)
{
    if (tags_.empty() || !same_name(tags_.back(), tag))
        throw std::logic_error("Unexpected HTML closing tag: " + std::string(tag));

    tags_.pop_back();
    write_indent();
    out_ << "</" << tag << ">\n";
}

void HtmlWriter::element(std::string_view tag, std::string_view value, Attributes attributes)
{
    write_start(tag, attributes, false);
    text(value);
    out_ << "</" << tag << ">\n";
}

void HtmlWriter::void_tag(std::string_view tag, Attributes attributes)
{
    write_start(tag, attributes, true);
    newline();
}

void HtmlWriter::indent()
{
    ++indent_;
}

void HtmlWriter::unindent()
{
    if (indent_ > 0)
        --indent_;
}

void HtmlWriter::raw(std::string_view html)
{
    out_ << html;
}

void HtmlWriter::text(std::string_view value)
{
    out_ << escape_html(value);
}

void HtmlWriter::line(std::string_view html)
{
    write_indent();
    raw(html);
    newline();
}

void HtmlWriter::newline()
{
    out_.put('\n');
}

}
