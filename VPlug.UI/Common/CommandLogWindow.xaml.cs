using System.Windows;

namespace VPlug.UI.Common
{
    public partial class CommandLogWindow : Window
    {
        public CommandLogWindow(string text)
        {
            InitializeComponent();
            LogText.Text = text;
        }
    }
}
