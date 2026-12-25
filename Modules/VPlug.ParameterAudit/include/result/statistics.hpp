#pragma once

#include <cstddef>
#include <optional>

namespace vplug::modules::parameterAudit::result
{
/// Счётчики одного уровня отчёта. Единицей учёта служит правило, элемент или группа.
class Statistics
{
public:
    /// Учитывает один результат. Передай true при успехе и false при нарушении.
    void record(bool success) noexcept
    {
        ++total_;
        if(!success)
            ++failed_;
    }

    /// Прибавляет счётчики того же уровня. Общий процент вычисляется по суммарным значениям.
    void merge(const Statistics& other) noexcept
    {
        total_ += other.total_;
        failed_ += other.failed_;
    }

    /// Общее число учтённых результатов, включая неуспешные.
    std::size_t total() const noexcept { return total_; }
    /// Количество результатов с нарушениями.
    std::size_t failed() const noexcept { return failed_; }
    /// Количество успешных результатов.
    std::size_t passed() const noexcept { return total_ - failed_; }
    /// Возвращает true, если есть хотя бы один результат и все проверки успешны.
    bool is_passed() const noexcept { return total_ != 0 && failed_ == 0; }

    /// Процент успешных проверок от 0 до 100. При отсутствии проверок возвращает std::nullopt для вывода прочерка.
    std::optional<double> percent() const noexcept
    {
        if(total_ == 0)
            return std::nullopt;

        return 100.0 * passed() / total_;
    }

private:
    /// Число результатов, добавленных через record и merge.
    std::size_t total_ = 0;
    /// Число неуспешных результатов среди total_.
    std::size_t failed_ = 0;
};
}
