using DrawERR.Models;
using System;
using System.Collections.Generic;
using System.Collections.ObjectModel;
using System.ComponentModel;
using System.Linq;
using System.Runtime.CompilerServices;
using System.Windows;
using System.Windows.Media;

namespace DrawERR.ViewModels
{
    // Общая база для любой фигуры на холсте: листовой фигуры или группы
    public abstract class FigureViewModel : INotifyPropertyChanged
    {
        protected FigureViewModel(ShapeItem model)
        {
            Model = model;
        }

        public ShapeItem Model { get; }
        public string Id => Model.Id;

        private bool _isSelected;

        public bool IsSelected
        {
            get => _isSelected;
            set
            {
                if (_isSelected == value) return;
                _isSelected = value;
                Model.IsSelected = value;
                OnPropertyChanged();
            }
        }

        // Можно ли выделить фигуру кликом по её подложке.
        // У фигур, вложенных в группу, — false: клик выделяет группу, а не элемент.
        private bool _isSelectableInCanvas = true;

        public bool IsSelectableInCanvas
        {
            get => _isSelectableInCanvas;
            set
            {
                if (_isSelectableInCanvas == value) return;
                _isSelectableInCanvas = value;
                OnPropertyChanged();
            }
        }

        public abstract Rect Bounds { get; }
        public abstract string DisplayName { get; }

        // Все точки фигуры рекурсивно (для трансформаций)
        public abstract IEnumerable<PointViewModel> Points { get; }

        // Все листовые фигуры (для поиска точки, примагничивания и т.п.)
        public abstract IEnumerable<ShapeViewModel> LeafShapes { get; }

        public abstract void Initialize();

        public event PropertyChangedEventHandler PropertyChanged;

        protected virtual void OnPropertyChanged([CallerMemberName] string propertyName = null)
        {
            PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(propertyName));
        }
    }

    public class ShapeViewModel : FigureViewModel
    {
        private int _selectedPointIndex = -1;

        public ShapeViewModel(ShapeItem model) : base(model)
        {
        }

        public ShapeItem Shape => Model;
        public ShapeType Type => Model.Type;

        // Коллекция точек с координатами для привязки
        public ObservableCollection<PointViewModel> PointViewModels { get; } = new ObservableCollection<PointViewModel>();

        // Коллекция линий с координатами для рисования
        public ObservableCollection<LineInfo> Lines { get; } = new ObservableCollection<LineInfo>();

        public override IEnumerable<PointViewModel> Points => PointViewModels;

        public override IEnumerable<ShapeViewModel> LeafShapes
        {
            get { yield return this; }
        }

        public override Rect Bounds => Model.GetBounds();

        public override string DisplayName
        {
            get
            {
                return Type switch
                {
                    ShapeType.Point => $"Точка",
                    ShapeType.Line => $"Прямая ({Model.Points.Count} точек)",
                    ShapeType.Triangle => $"Треугольник ({Model.Points.Count} точек)",
                    _ => $"{Type}"
                };
            }
        }

        // Инициализация ViewModel из модели
        public override void Initialize()
        {
            PointViewModels.Clear();
            Lines.Clear();

            foreach (var pt in Model.Points)
            {
                var vm = new PointViewModel(pt);
                vm.PropertyChanged += (s, e) => NotifyChanged();
                PointViewModels.Add(vm);
            }

            NotifyChanged();
        }

        // Выбранная точка (индекс)
        public int SelectedPointIndex
        {
            get => _selectedPointIndex;
            set
            {
                _selectedPointIndex = value;
                OnPropertyChanged();
                OnPropertyChanged(nameof(SelectedPoint));
            }
        }

        public PointViewModel SelectedPoint
        {
            get => _selectedPointIndex >= 0 && _selectedPointIndex < PointViewModels.Count
                ? PointViewModels[_selectedPointIndex] : null;
            set
            {
                if (value == null)
                    _selectedPointIndex = -1;
                else
                {
                    var idx = PointViewModels.IndexOf(value);
                    _selectedPointIndex = idx >= 0 ? idx : -1;
                }
                OnPropertyChanged();
                OnPropertyChanged(nameof(SelectedPointIndex));
            }
        }

        // Переключение выделения точки
        public void TogglePointSelection(int index)
        {
            if (_selectedPointIndex == index)
                SelectedPointIndex = -1; // отмена выделения
            else
                SelectedPointIndex = index;
        }

        private void NotifyChanged()
        {
            Lines.Clear();
            for (int i = 0; i < Model.Lines.Count; i++)
            {
                var lineDef = Model.Lines[i];
                if (lineDef.FromIndex < PointViewModels.Count && lineDef.ToIndex < PointViewModels.Count)
                {
                    var p1 = PointViewModels[lineDef.FromIndex];
                    var p2 = PointViewModels[lineDef.ToIndex];
                    Lines.Add(new LineInfo
                    {
                        Points = new PointCollection(new[] { new Point(p1.X, p1.Y), new Point(p2.X, p2.Y) }),
                        Stroke = lineDef.Stroke,
                        StrokeThickness = lineDef.StrokeThickness
                    });
                }
            }
            OnPropertyChanged(nameof(Lines));
            OnPropertyChanged(nameof(Bounds));
        }
    }

    // ViewModel точки для привязки свойств
    public class PointViewModel : INotifyPropertyChanged
    {
        private ShapePoint _model;

        public PointViewModel(ShapePoint model)
        {
            _model = model;
        }

        public double X
        {
            get => _model.Position.X;
            set
            {
                _model.Position = new Point(value, _model.Position.Y);
                OnPropertyChanged();
            }
        }

        public double Y
        {
            get => _model.Position.Y;
            set
            {
                _model.Position = new Point(_model.Position.X, value);
                OnPropertyChanged();
            }
        }

        public Brush Fill
        {
            get => _model.Fill;
            set
            {
                _model.Fill = value;
                OnPropertyChanged();
            }
        }

        public double Radius
        {
            get => _model.Radius;
            set
            {
                _model.Radius = value;
                OnPropertyChanged();
            }
        }

        public double Z
        {
            get => _model.Z;
            set
            {
                _model.Z = value;
                OnPropertyChanged();
            }
        }

        public event PropertyChangedEventHandler PropertyChanged;

        protected virtual void OnPropertyChanged([CallerMemberName] string propertyName = null)
        {
            PropertyChanged?.Invoke(this, new PropertyChangedEventArgs(propertyName));
        }
    }

    // Информация о линии для рисования
    public class LineInfo
    {
        public PointCollection Points { get; set; }
        public Brush Stroke { get; set; }
        public double StrokeThickness { get; set; }
    }

    // ViewModel группы фигур. Может содержать как обычные фигуры, так и другие группы.
    public class GroupViewModel : FigureViewModel
    {
        public GroupViewModel(GroupModel model) : base(model)
        {
        }

        // Конструктор с готовыми дочерними ViewModel (используется при группировке)
        public GroupViewModel(GroupModel model, IEnumerable<FigureViewModel> childViewModels) : base(model)
        {
            foreach (var childVm in childViewModels)
                AttachChild(childVm);
        }

        public GroupModel Group => (GroupModel)Model;

        // Дочерние элементы: фигуры и вложенные группы
        public ObservableCollection<FigureViewModel> Children { get; } = new ObservableCollection<FigureViewModel>();

        public override IEnumerable<PointViewModel> Points => Children.SelectMany(c => c.Points);

        public override IEnumerable<ShapeViewModel> LeafShapes => Children.SelectMany(c => c.LeafShapes);

        public override Rect Bounds => Model.GetBounds();

        public override string DisplayName => $"Группа ({Children.Count} фигур)";

        private void AttachChild(FigureViewModel childVm)
        {
            childVm.PropertyChanged += Child_PropertyChanged;
            childVm.IsSelectableInCanvas = false;
            Children.Add(childVm);
        }

        private void Child_PropertyChanged(object sender, PropertyChangedEventArgs e)
        {
            // При перемещении точки меняются границы группы и её проекция
            if (e.PropertyName == nameof(Bounds))
                OnPropertyChanged(nameof(Bounds));
        }

        // Отвязывает дочерние элементы (используется при разгруппировке)
        public void DetachChildren()
        {
            foreach (var child in Children)
                child.PropertyChanged -= Child_PropertyChanged;
            Children.Clear();
        }

        // Инициализация ViewModel из модели (в том числе для загрузки из файла и вложенных групп)
        public override void Initialize()
        {
            foreach (var child in Children.ToList())
                child.PropertyChanged -= Child_PropertyChanged;
            Children.Clear();

            foreach (var childModel in Group.Children)
            {
                FigureViewModel childVm = childModel is GroupModel nested
                    ? new GroupViewModel(nested)
                    : new ShapeViewModel(childModel);

                childVm.Initialize();
                AttachChild(childVm);
            }
        }
    }
}
