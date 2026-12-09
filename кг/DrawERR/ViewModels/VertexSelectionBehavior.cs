using System;
using System.Collections.Generic;
using System.Windows;
using System.Windows.Controls;
using System.Windows.Input;
using System.Windows.Media;
using System.Windows.Shapes;

namespace DrawERR.ViewModels
{
    public static class VertexSelectionBehavior
    {
        private const double FocalLength = 500.0;

        // Радиус примагничивания (в экранных пикселях при Z = 0)
        private const double SnapDistance = 14.0;

        public static readonly DependencyProperty IsSelectableProperty =
            DependencyProperty.RegisterAttached("IsSelectable", typeof(bool), typeof(VertexSelectionBehavior),
                new PropertyMetadata(false, OnIsSelectableChanged));

        public static bool GetIsSelectable(DependencyObject obj) => (bool)obj.GetValue(IsSelectableProperty);
        public static void SetIsSelectable(DependencyObject obj, bool value) => obj.SetValue(IsSelectableProperty, value);

        // ---- Состояние активного перетаскивания точки ----
        private static PointViewModel _dragPoint;
        private static MainViewModel _dragMain;
        private static UIElement _dragElement;
        private static Point _dragStartPos;      // позиция мыши в момент захвата (оконные координаты)
        private static double _startX, _startY, _startZ;

        private static void OnIsSelectableChanged(object sender, DependencyPropertyChangedEventArgs e)
        {
            if (sender is Ellipse ellipse)
            {
                if ((bool)e.NewValue)
                {
                    ellipse.MouseLeftButtonDown += Ellipse_MouseLeftButtonDown;
                    ellipse.MouseMove += Ellipse_MouseMove;
                    ellipse.MouseLeftButtonUp += Ellipse_MouseLeftButtonUp;
                    ellipse.LostMouseCapture += Ellipse_LostMouseCapture;
                    ellipse.Cursor = Cursors.SizeAll;
                }
                else
                {
                    ellipse.MouseLeftButtonDown -= Ellipse_MouseLeftButtonDown;
                    ellipse.MouseMove -= Ellipse_MouseMove;
                    ellipse.MouseLeftButtonUp -= Ellipse_MouseLeftButtonUp;
                    ellipse.LostMouseCapture -= Ellipse_LostMouseCapture;
                    ellipse.Cursor = null;
                }
            }
        }

        private static void Ellipse_MouseLeftButtonDown(object sender, MouseButtonEventArgs e)
        {
            if (sender is not Ellipse ellipse) return;
            if (ellipse.DataContext is not PointViewModel pointVm) return;

            var mainVm = FindMainViewModel(ellipse);
            if (mainVm == null) return;

            // Находим фигуру, которой принадлежит точка (с учётом поиска в группах)
            var shapeVm = FindOwningShape(pointVm, mainVm) ?? FindShapeViewModel(ellipse);
            if (shapeVm == null) return;

            // Выделяем фигуру, которой принадлежит точка
            mainVm.SelectFigure(shapeVm, false);

            int index = shapeVm.PointViewModels.IndexOf(pointVm);
            if (index >= 0)
                shapeVm.SelectedPointIndex = index;

            // Начинаем перетаскивание
            _dragPoint = pointVm;
            _dragMain = mainVm;
            _dragElement = ellipse;
            _dragStartPos = e.GetPosition(GetReferenceElement(ellipse));
            _startX = pointVm.X;
            _startY = pointVm.Y;
            _startZ = pointVm.Z;

            ellipse.CaptureMouse();
            e.Handled = true;
        }

        private static void Ellipse_MouseMove(object sender, MouseEventArgs e)
        {
            if (_dragPoint == null || !ReferenceEquals(sender, _dragElement)) return;

            if (e.LeftButton != MouseButtonState.Pressed)
            {
                EndDrag();
                return;
            }

            var pos = e.GetPosition(GetReferenceElement(_dragElement));
            double dx = pos.X - _dragStartPos.X;
            double dy = pos.Y - _dragStartPos.Y;

            double scale = FocalLength / (FocalLength + _startZ);
            if (scale <= 0.05) scale = 0.05;

            _dragPoint.X = _startX + dx / scale;
            _dragPoint.Y = _startY + dy / scale;

            // Примагничивание к ближайшей точке
            SnapToNearest(_dragPoint);

            e.Handled = true;
        }

        private static void Ellipse_MouseLeftButtonUp(object sender, MouseButtonEventArgs e)
        {
            if (ReferenceEquals(sender, _dragElement))
            {
                EndDrag();
                e.Handled = true;
            }
        }

        private static void Ellipse_LostMouseCapture(object sender, MouseEventArgs e)
        {
            if (ReferenceEquals(sender, _dragElement))
                EndDrag();
        }

        private static void EndDrag()
        {
            var el = _dragElement;
            _dragPoint = null;
            _dragMain = null;
            _dragElement = null;
            if (el != null && el.IsMouseCaptured)
                el.ReleaseMouseCapture();
        }

        /// <summary>Притягивает перетаскиваемую точку к ближайшей точке, если та в радиусе SnapDistance.</summary>
        private static void SnapToNearest(PointViewModel point)
        {
            if (_dragMain == null || point == null) return;

            double scale = FocalLength / (FocalLength + point.Z);
            if (scale <= 0.05) scale = 0.05;
            double tolerance = SnapDistance / scale;

            PointViewModel best = null;
            double bestDist = tolerance;
            var seen = new HashSet<PointViewModel>();

            void Consider(PointViewModel other)
            {
                if (other == null || ReferenceEquals(other, point)) return;
                if (!seen.Add(other)) return;
                var dx = other.X - point.X;
                var dy = other.Y - point.Y;
                var dz = other.Z - point.Z;
                double d = Math.Sqrt(dx * dx + dy * dy + dz * dz);
                if (d < bestDist)
                {
                    bestDist = d;
                    best = other;
                }
            }

            // Учитываем точки всех фигур, включая вложенные в группы
            foreach (var s in _dragMain.LeafShapes)
                foreach (var p in s.PointViewModels)
                    Consider(p);

            if (best != null)
            {
                point.X = best.X;
                point.Y = best.Y;
                point.Z = best.Z;
            }
        }

        /// <summary>Стабильный элемент для перевода смещения мыши в пиксели канваса.</summary>
        private static IInputElement GetReferenceElement(DependencyObject obj)
        {
            return Window.GetWindow(obj);
        }

        /// <summary>Находит фигуру (в т.ч. внутри групп), которой принадлежит точка.</summary>
        private static ShapeViewModel FindOwningShape(PointViewModel pointVm, MainViewModel mainVm)
        {
            foreach (var s in mainVm.LeafShapes)
                if (s.PointViewModels.Contains(pointVm)) return s;

            return null;
        }

        private static ShapeViewModel FindShapeViewModel(DependencyObject obj)
        {
            var current = obj;
            while (current != null)
            {
                if (current is FrameworkElement fe)
                {
                    if (fe.DataContext is ShapeViewModel vm) return vm;
                    if (fe.Parent is ItemsControl ic && ic.DataContext is ShapeViewModel vm2) return vm2;
                }
                current = VisualTreeHelper.GetParent(current);
            }
            return null;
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