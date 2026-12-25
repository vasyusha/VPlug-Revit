using System;
using System.Collections.Generic;
using System.Linq;
using System.Text;
using System.Windows;
using Microsoft.Win32;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;

namespace VPlug.UI.ParameterAudit
{
    /// <summary>
    /// Логика взаимодействия для ParameterAuditWindow.xaml
    /// </summary>

    public partial class ParameterAuditWindow : Window
    {
        /// <summary>Журнал всех запусков в текущем окне.</summary>
        private readonly StringBuilder commandLog = new StringBuilder();

        /// <summary>Добавляет запись в журнал текущего запуска команды.</summary>

        public void AppendLog(string message)
        {
            commandLog.AppendLine(message);
        }

        private void OpenCommandLog_Click(object sender, RoutedEventArgs e)
        {
            var logWindow = new VPlug.UI.Common.CommandLogWindow(commandLog.ToString()) { Owner = this };
            logWindow.ShowDialog();
        }

        /// <summary>Передаёт адаптеру путь выбранной конфигурации.</summary>
        public event Action<string> ConfigFileSelected;
        /// <summary>Запускает аудит отмеченных групп в выбранной области.</summary>
        public event Action StartAudit;
        /// <summary>Освобождает предыдущий отчёт при изменении условий проверки.</summary>
        public event Action ResultsInvalidated;
        /// <summary>Передаёт адаптеру путь, подтверждённый в диалоге сохранения.</summary>
        public event Action<string> ExportHtmlRequested;

        /// <summary>Просит адаптер получить 3D-виды заново для выбранного документа.</summary>
        public event Action ModelChanged;

        /// <summary>Ноль — основной документ. Для связи возвращается ID её экземпляра в основном документе.</summary>
        public int SelectedLinkId
        {
            get
            {
                if (MainModelRadioButton.IsChecked == true)
                    return 0;
                if (LinkModelComboBox.SelectedValue is int id)
                    return id;

                throw new InvalidOperationException("Выберите связанный файл.");
            }
        }

        /// <summary>Пока связь не выбрана, нельзя запрашивать её виды или запускать аудит.</summary>
        private bool HasModel => MainModelRadioButton.IsChecked == true || LinkModelComboBox.SelectedValue is int;

        /// <summary>Ноль означает всю модель. Только явный выбор этой строки разрешает проверку всего документа.</summary>
        public int SelectedViewId
        {
            get
            {
                if (VerificationAreaComboBox.SelectedValue is int id)
                    return id;

                throw new InvalidOperationException("Выберите всю модель или 3D-вид.");
            }
        }

        /// <summary>При смене области или групп нельзя экспортировать результаты прежнего отбора.</summary>
        private void ResetResults()
        {
            ResultsInvalidated?.Invoke();
            ExportHtmlButton.IsEnabled = false;
            SetPathHtmlTextBox.Clear();
            TimeWorkTextBlock.Text = "";
            AuditInfoDataGrid.Items.Clear();
            StatusTextBlock.Text = !HasModel ? "Выберите связанный файл" :
                !configReady ? "Выберите конфигурацию" :
                selectedGroupIds.Count == 0 ? "Выберите группы" :
                VerificationAreaComboBox.SelectedIndex < 0 ? "Выберите область проверки" : "Готово к проверке";
        }

        /// <summary>Открывает экспорт после получения всех групп, включая группы без элементов.</summary>
        public void AuditCompleted(double seconds)
        {
            ExportHtmlButton.IsEnabled = AuditInfoDataGrid.Items.Count > 0;
            StatusTextBlock.Text = ExportHtmlButton.IsEnabled ? "Проверка завершена" : "Нет выбранных групп";
            TimeWorkTextBlock.Text = $"Время проверки: {seconds:F3} с";
        }

        /// <summary>Показывает путь только после успешной записи на диск.</summary>
        public void ReportSaved(string path)
        {
            SetPathHtmlTextBox.Text = path;
            SetPathHtmlTextBox.CaretIndex = path.Length;
            StatusTextBlock.Text = "Отчёт сохранён";
            AppendLog("Сохранён отчёт: " + path);
        }

        // При сбое сохранения оставляем результат доступным для повторной попытки.
        public void ShowFailure(string message)
        {
            AppendLog(message);
            StatusTextBlock.Text = "Ошибка — см. журнал";
            MessageBox.Show(this, message, "VPlug", MessageBoxButton.OK, MessageBoxImage.Error);
        }

        private void ExportHtmlButton_Click(object sender, RoutedEventArgs e)
        {
            if (!ExportHtmlButton.IsEnabled) return;
            // При отмене сохраняем прежний путь и возможность повторной выгрузки.
            var dialog = new SaveFileDialog
            {
                Title = "Сохранить отчёт проверки параметров",
                Filter = "Отчёт HTML (*.html)|*.html",
                FileName = $"VPlug_Аудит_{DateTime.Now:yyyy-MM-dd_HH-mm-ss}.html",
                DefaultExt = ".html",
                AddExtension = true,
                OverwritePrompt = true,
                CheckPathExists = true
            };
            if (dialog.ShowDialog(this) != true) return;
            if (!dialog.FileName.EndsWith(".html", StringComparison.OrdinalIgnoreCase))
            {
                ShowFailure("Укажите расширение файла .html");
                return;
            }
            StatusTextBlock.Text = "Сохранение отчёта…";
            ExportHtmlRequested?.Invoke(dialog.FileName);
        }

        private readonly HashSet<string> selectedGroupIds = new HashSet<string>(StringComparer.Ordinal);
        private bool configReady;

        // Адаптер проверяет ID без прямого доступа к изменяемой коллекции.
        public bool IsGroupSelected(string id) => configReady && selectedGroupIds.Contains(id);

        public void SetConfigReady(bool ready)
        {
            configReady = ready;
            if (!ready)
            {
                selectedGroupIds.Clear();
                PointStackPanel.Children.Clear();
            }
            ResetResults();
            UpdateSelectionState();
        }

        /// <summary>Показывает статистику группы. Прочерк означает отсутствие проверок.</summary>
        public void AddGroupResult(string name, ulong total, ulong failed)
        {
            AuditInfoDataGrid.Items.Add(new
            {
                Group = name,
                ElementCount = total,
                ErrorCount = total == 0 ? "—" : failed.ToString()
            });
        }

        public ParameterAuditWindow()
        {
            InitializeComponent();
            SelectAllListButton.Click += SelectAllListButton_Click;
            SetConfigReady(false);
            SetConfigButton.Click += SetConfigButton_Click;
            StartAuditButton.Click += StartAuditButton_Click;
            LogButton.Click += OpenCommandLog_Click;
            ExportHtmlButton.Click += ExportHtmlButton_Click;
            MainModelRadioButton.Checked += OnModelModeChanged;
            LinkModelRadioButton.Checked += OnModelModeChanged;
            LinkModelComboBox.SelectionChanged += OnLinkChanged;
            VerificationAreaComboBox.SelectionChanged += OnVerificationAreaChanged;
        }

        private void TitleBar_MouseLeftButtonDown(object sender, MouseButtonEventArgs e)
        {
            if (e.LeftButton == MouseButtonState.Pressed)
                DragMove();
        }

        private void MinimizeButton_Click(object sender, RoutedEventArgs e)
        {
            WindowState = WindowState.Minimized;
        }

        private void SetConfigButton_Click(object sender, RoutedEventArgs e)
        {
            var dialog = new OpenFileDialog
            {
                Title = "Выберите файл конфигурации аудита",
                Filter = "Файлы конфигурации JSON (*.json)|*.json",
                CheckFileExists = true
            };

            if (dialog.ShowDialog(this) == true)
            {
                string path = dialog.FileName;
                SetConfigTextBox.Text = path;
                ConfigFileSelected?.Invoke(path);
            }
        }

        private void StartAuditButton_Click( object sender, RoutedEventArgs e )
        {
            ResetResults();
            StatusTextBlock.Text = "Проверка…";
            StartAudit?.Invoke();
        }

        private void UpdateSelectionState()
        {
            int count = PointStackPanel.Children.Count;
            SelectAllListButton.IsEnabled = configReady && count > 0;
            SelectAllListButton.Content = count > 0 && selectedGroupIds.Count == count
                ? "Снять всё" : "Выбрать всё";
            StartAuditButton.IsEnabled = HasModel && configReady && selectedGroupIds.Count > 0
                && VerificationAreaComboBox.SelectedIndex >= 0;
        }

        // Одиночный и массовый выбор проходят через один обработчик.
        private void OnGroupSelectionChanged(object sender, RoutedEventArgs e)
        {
            var box = (CheckBox)sender;
            string id = (string)box.Tag;
            if (box.IsChecked == true)
                selectedGroupIds.Add(id);
            else
                selectedGroupIds.Remove(id);

            ResetResults();
            UpdateSelectionState();
        }

        private void SelectAllListButton_Click(object sender, RoutedEventArgs e)
        {
            bool select = selectedGroupIds.Count != PointStackPanel.Children.Count;
            foreach (CheckBox box in PointStackPanel.Children)
                box.IsChecked = select;
        }

        /// <summary>Ключ — уникальный ID группы, значение — отображаемое имя.</summary>
        public void SetGroupsSelection(Dictionary<string, string> groups)
        {
            PointStackPanel.Children.Clear();
            selectedGroupIds.Clear();
            var style = (Style)FindResource("PrimaryCheckBoxStyle");
            foreach (var group in groups)
            {
                var box = new CheckBox
                {
                    Content = group.Value,
                    Tag = group.Key,
                    Style = style,
                    Foreground = Brushes.White,
                    Margin = new Thickness(6, 6, 0, 0)
                };
                box.Checked += OnGroupSelectionChanged;
                box.Unchecked += OnGroupSelectionChanged;
                PointStackPanel.Children.Add(box);
            }
            UpdateSelectionState();
        }

        /// <summary>Один пункт на загруженный файл. Служебная строка без ID не выбирает связь автоматически.</summary>
        public void SetLinkedModels(Dictionary<int, string> links)
        {
            LinkModelComboBox.Items.Clear();
            LinkModelComboBox.Items.Add(new ComboBoxItem
            {
                Content = links.Count == 0 ? "Нет загруженных связей Revit" : "Выберите связанную модель",
                IsEnabled = false
            });

            foreach (var link in links.OrderBy(x => x.Value, StringComparer.CurrentCultureIgnoreCase))
            {
                LinkModelComboBox.Items.Add(new ComboBoxItem
                {
                    Content = link.Value,
                    Tag = link.Key,
                    ToolTip = link.Value
                });
            }

            LinkModelComboBox.IsEnabled = links.Count > 0;
            LinkModelComboBox.SelectedIndex = 0;
        }

        /// <summary>Строка выбора файла нужна только в режиме проверки связи.</summary>
        private void OnModelModeChanged(object sender, RoutedEventArgs e)
        {
            var visibility = LinkModelRadioButton.IsChecked == true ? Visibility.Visible : Visibility.Collapsed;
            LinkModelTextBlock.Visibility = visibility;
            LinkModelComboBox.Visibility = visibility;
            RefreshModel();
        }

        /// <summary>Переключает документ без повторной загрузки JSON.</summary>
        private void OnLinkChanged(object sender, SelectionChangedEventArgs e)
        {
            if (LinkModelRadioButton.IsChecked == true)
                RefreshModel();
        }

        /// <summary>ID вида действителен только в своей модели. До загрузки нового списка проверка заблокирована.</summary>
        private void RefreshModel()
        {
            VerificationAreaComboBox.IsEnabled = false;
            VerificationAreaComboBox.Items.Clear();
            ResetResults();
            UpdateSelectionState();
            if (HasModel)
                ModelChanged?.Invoke();
        }

        /// <summary>При смене области сохраняет выбранные группы, но сбрасывает таблицу и экспорт.</summary>
        private void OnVerificationAreaChanged(object sender, SelectionChangedEventArgs e)
        {
            ResetResults();
            UpdateSelectionState();
        }

        /// <summary>Добавляет доступные 3D-виды по алфавиту. Ключ — ID вида в текущем документе.</summary>
        public void SetVerificationArea(Dictionary<int, string> views)
        {
            VerificationAreaComboBox.Items.Clear();
            VerificationAreaComboBox.Items.Add(new ComboBoxItem { Content = "Вся модель", Tag = 0 });

            foreach (var view in views.OrderBy(x => x.Value, StringComparer.CurrentCultureIgnoreCase))
            {
                var item = new ComboBoxItem
                {
                    Content = $"3D-вид · {view.Value} (ID {view.Key})",
                    Tag = view.Key,
                    ToolTip = view.Value
                };
                // Поиск с клавиатуры начинается с имени вида, например IFC.
                TextSearch.SetText(item, view.Value);
                VerificationAreaComboBox.Items.Add(item);
            }

            VerificationAreaComboBox.IsEnabled = true;
            VerificationAreaComboBox.SelectedIndex = 0;
        }
    }
}
