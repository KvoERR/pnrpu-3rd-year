using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Shapes;

namespace DrawERR.ViewModels
{
    public static class FigureSelectionBehavior
    {
        public static readonly DependencyProperty IsSelectableProperty =
            DependencyProperty.RegisterAttached("IsSelectable", typeof(bool), typeof(FigureSelectionBehavior),
                new PropertyMetadata(false, OnIsSelectableChanged));

        public static bool GetIsSelectable(DependencyObject obj) => (bool)obj.GetValue(IsSelectableProperty);
        public static void SetIsSelectable(DependencyObject obj, bool value) => obj.SetValue(IsSelectableProperty, value);

        private static void OnIsSelectableChanged(object sender, DependencyPropertyChangedEventArgs e)
        {
            if (sender is Rectangle rectangle)
            {
                if ((bool)e.NewValue)
                {
                    rectangle.MouseLeftButtonDown += Rectangle_MouseLeftButtonDown;
                    rectangle.Cursor = Cursors.Hand;
                }
                else
                {
                    rectangle.MouseLeftButtonDown -= Rectangle_MouseLeftButtonDown;
                    rectangle.Cursor = null;
                }
            }
        }

        private static void Rectangle_MouseLeftButtonDown(object sender, MouseButtonEventArgs e)
        {
            if (sender is not Rectangle rectangle) return;
            if (rectangle.DataContext is not FigureViewModel figure) return;

            // Вложенные в группу фигуры выделяются вместе с группой, а не по отдельности
            if (!figure.IsSelectableInCanvas) return;

            var mainVm = FindMainViewModel(rectangle);
            if (mainVm == null) return;

            bool toggle = (Keyboard.Modifiers & ModifierKeys.Control) != 0;
            mainVm.SelectFigure(figure, toggle);

            e.Handled = true;
        }

        private static MainViewModel FindMainViewModel(DependencyObject obj)
        {
            var current = obj;
            while (current != null)
            {
                if (current is FrameworkElement fe)
                {
                    if (fe.DataContext is MainViewModel vm) return vm;
                }
                current = VisualTreeHelper.GetParent(current);
            }
            return null;
        }
    }
}
