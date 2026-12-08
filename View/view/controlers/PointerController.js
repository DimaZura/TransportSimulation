/**
 * PointerController.js
 * Управляет базовыми состояниями мыши: выделением объектов (узлов, регионов)
 * и панорамированием холста.
 */
export class PointerController {
  /**
   * @param {View} view - Главный экземпляр View
   * @param {EditorController} editorController - Контроллер редактирования сети
   * @param {RouteController} routeController - Контроллер управления маршрутами
   * @param {EditorState} editorState - Состояние редактирования
   */
  constructor(view, editorController, routeController, editorState) {
    this.view = view;
    this.canvas = view.canvas;
    this.editor = editorController;
    this.routeController = routeController;
    this.state = editorState;

    this.draggedNode = null;
    this.isRightClickPanning = false;
    this.lastMousePos = { x: 0, y: 0 };

    // Сохраняем ссылки на обработчики для корректной отписки в destroy()
    this._onMouseDown = (e) => this.onMouseDown(e);
    this._onMouseMove = (e) => this.onMouseMove(e);
    this._onMouseUp = (e) => this.onMouseUp(e);
    this._onContextMenu = (e) => e.preventDefault();

    this.initPointerEvents();
  }

  initPointerEvents() {
    this.canvas.addEventListener("mousedown", this._onMouseDown);
    this.canvas.addEventListener("mousemove", this._onMouseMove);
    this.canvas.addEventListener("mouseup", this._onMouseUp);
    this.canvas.addEventListener("contextmenu", this._onContextMenu);
  }

  destroy() {
    this.canvas.removeEventListener("mousedown", this._onMouseDown);
    this.canvas.removeEventListener("mousemove", this._onMouseMove);
    this.canvas.removeEventListener("mouseup", this._onMouseUp);
    this.canvas.removeEventListener("contextmenu", this._onContextMenu);
  }

  /** Получение локальных координат мыши на Canvas */
  _getMouseCoords(event) {
    const rect = this.canvas.getBoundingClientRect();
    return {
      x: event.clientX - rect.left,
      y: event.clientY - rect.top,
    };
  }

  onMouseDown(event) {
    const coords = this._getMouseCoords(event);
    this.lastMousePos = coords;

    // Правая кнопка мыши — панорамирование
    if (event.button === 2) {
      this.isRightClickPanning = true;
      this.state.setActiveOperation("panning");
      return;
    }

    // Левая кнопка мыши в режиме выделения ("select")
    if (event.button === 0 && this.state.mode === "select") {
      this._handleSelectClick(coords);
    }
  }

  /** Обработка клика выделения: сначала проверяем узлы, затем регионы сетки */
  _handleSelectClick(coords) {
    // Используем публичный метод поиска узла (с фолбэком на _getNodeAt для совместимости)
    const findNode = this.editor.getNodeAt ?? this.editor._getNodeAt;
    const clickedNode = findNode.call(this.editor, coords.x, coords.y);

    if (clickedNode) {
      this.state.setSelectedObject(clickedNode.id);
      this.draggedNode = clickedNode;
      this.state.setActiveOperation("dragging_node");
      return;
    }

    // Используем публичный метод View вместо прямого доступа к hitTester
    const hitRegion = this.view.getRegionAtCoordinates(coords.x, coords.y);

    if (hitRegion) {
      this.state.setSelectedObject(`region_${hitRegion.region.id}`);
    } else {
      this.state.setSelectedObject(null);
    }
  }

  onMouseMove(event) {
    const coords = this._getMouseCoords(event);

    if (this.state.activeOperation === "panning" && this.isRightClickPanning) {
      const dx = coords.x - this.lastMousePos.x;
      const dy = coords.y - this.lastMousePos.y;
      this.lastMousePos = coords;
      // Место для смещения камеры/трансформации при реализации панорамирования
      void dx;
      void dy;
      return;
    }

    if (this.state.activeOperation === "dragging_node" && this.draggedNode) {
      this.lastMousePos = coords;
      // Перерисовка потребуется, когда будет реализовано перемещение узла по клеткам
    }
  }

  onMouseUp(event) {
    if (event.button === 0 && this.state.activeOperation === "dragging_node") {
      this.draggedNode = null;
      this.state.setActiveOperation(null);
    }

    if (event.button === 2 && this.isRightClickPanning) {
      this.isRightClickPanning = false;
      if (this.state.activeOperation === "panning") {
        this.state.setActiveOperation(null);
      }
    }
  }
}
