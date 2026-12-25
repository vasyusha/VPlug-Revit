#pragma once

#include "html_writer.hpp"

namespace vplug::reporting::html::components
{

// Фирменная шапка VPlug. Атрибуты относятся к внешнему тегу header.
// Разметку страницы и карточек каждый отчёт задаёт через HtmlWriter.
void write_header(HtmlWriter& writer, HtmlWriter::Attributes attributes = {});

}
