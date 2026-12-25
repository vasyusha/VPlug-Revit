using System.Windows.Media;
using System.Windows.Media.Imaging;

namespace VPlug.UI.Common
{
    /// <summary>Общие иконки команд для адаптеров разных версий Revit.</summary>
    public static class RibbonIcons
    {
        /// <summary>Основная кнопка на ленте.</summary>
        public static ImageSource ParameterAuditLarge { get; } = Load("ParameterAudit", 32);

        /// <summary>Компактный вариант той же кнопки.</summary>
        public static ImageSource ParameterAuditSmall { get; } = Load("ParameterAudit", 16);

        /// <summary>Загружает PNG из сборки целиком, чтобы поток можно было сразу закрыть.</summary>
        private static ImageSource Load(string name, int size)
        {
            using (var stream = typeof(RibbonIcons).Assembly.GetManifestResourceStream($"VPlug.UI.Icons.{name}.png"))
            {
                if (stream == null)
                    return null;

                var image = new BitmapImage();
                image.BeginInit();
                image.CacheOption = BitmapCacheOption.OnLoad;
                image.DecodePixelWidth = size;
                image.StreamSource = stream;
                image.EndInit();
                image.Freeze();
                return image;
            }
        }
    }
}
