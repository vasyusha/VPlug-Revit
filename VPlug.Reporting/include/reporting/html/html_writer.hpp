#pragma once

#include <cstddef>
#include <initializer_list>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>
#include <vector>

namespace vplug::reporting::html
{

// {"open"} выводит логический атрибут, {"title", ""} сохраняет пустое значение.
// Строки должны оставаться действительными до конца вызова метода записи.
struct HtmlAttribute
{
    std::string_view name;
    std::optional<std::string_view> value = std::nullopt;
};

class HtmlWriter final
{
public:
    using Attributes = std::initializer_list<HtmlAttribute>;

    // Поток принадлежит вызывающему коду и должен жить дольше HtmlWriter.
    explicit HtmlWriter(std::ostream& out);

    // Парные теги управляют отступами. Закрывать их нужно в обратном порядке.
    // Имена и назначение атрибутов задаёт разработчик. Значения экранируются.
    void open_tag(std::string_view tag, Attributes attributes = {});
    void close_tag(std::string_view tag);

    // Однострочный элемент с текстом. Текст передаётся без предварительного экранирования.
    void element(std::string_view tag, std::string_view value, Attributes attributes = {});

    // Одиночные теги HTML (meta, br, input и другие) не меняют вложенность.
    void void_tag(std::string_view tag, Attributes attributes = {});

    // Низкоуровневая запись. raw и line принимают только доверенную разметку.
    // line добавляет отступ и перевод строки, text экранирует пользовательский текст.
    void raw(std::string_view html);
    void text(std::string_view value);
    void line(std::string_view html);
    void newline();

    // Дополнительные ручные отступы для фрагментов, записанных через line.
    void indent();
    void unindent();

private:
    std::ostream& out_;
    std::size_t indent_ = 0;

    // Храним копии имён, поскольку аргумент open_tag может быть временной строкой.
    std::vector<std::string> tags_;

    void write_indent();
    void write_start(std::string_view tag, Attributes attributes, bool isVoid);
};

}
