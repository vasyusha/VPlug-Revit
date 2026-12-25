// Меняем один класс таблицы вместо обхода всех строк большой модели.
function filterRows(button, tableId, filter) {
    const table = document.getElementById(tableId);
    const group = button.closest('.table-filter');
    if (!table || !group) return;

    table.classList.toggle('filter-errors', filter === 'bad');
    table.classList.toggle('filter-success', filter === 'ok');
    group.querySelectorAll('.filter-btn').forEach(item => {
        item.classList.toggle('active', item === button);
        item.setAttribute('aria-pressed', String(item === button));
    });
}

// Один обработчик для всех групп. Данные модели не вставляются в код JavaScript.
document.addEventListener('click', event => {
    const button = event.target.closest('button[data-filter][aria-controls]');
    if (button) filterRows(button, button.getAttribute('aria-controls'), button.dataset.filter);
});
