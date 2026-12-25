#pragma once

#include "html_writer.hpp"

#include <string_view>

namespace vplug::reporting::html
{

/// Обрамляет содержимое отчёта общей разметкой, стилями и скриптами.
/// Между begin и end вызывающий код должен закрыть все открытые им теги.
class HtmlDocument final
{
private:
	HtmlWriter& writer_;

	void write_styles();
	void write_scripts();

public:
	explicit HtmlDocument(HtmlWriter& writer);

	void begin(std::string_view title);
	void end();
};

}
