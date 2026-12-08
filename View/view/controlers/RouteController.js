/**
 * RouteController.js
 * Интерактивное создание и редактирование маршрутов общественного транспорта.
 * Поддерживает пошаговое построение кликами по регионам/узлам с предпросмотром линии.
 */
export class RouteController {
  /**
   * @param {View} view - Главный экземпляр View
   * @param {EditorState} editorState - Модель состояния редактора
   * @param {NetworkModel} networkModel - Модель транспортной сети
   * @param {EditorController} [editorController] - Для поиска узлов под курсором
   */
  constructor(view, editorState, networkModel, editorController = null) {
    this.view = view;
    this.canvas = view.canvas;
    this.state = editorState;
    this.networkModel = networkModel;
    this.editor = editorController;

    this.currentMousePos = null;

    this._onMouseDown = (e) => this.handleMouseDown(e);
    this._onMouseMove = (e) => this.handleMouseMove(e);
    this._onKeyDown = (e) => this.handleKeyDown(e);

    this.initEvents();
  }

  initEvents() {
    this.canvas.addEventListener("mousedown", this._onMouseDown);
    this.canvas.addEventListener("mousemove", this._onMouseMove);
    window.addEventListener("keydown", this._onKeyDown);
  }

  destroy() {
    this.canvas.removeEventListener("mousedown", this._onMouseDown);
    this.canvas.removeEventListener("mousemove", this._onMouseMove);
    window.removeEventListener("keydown", this._onKeyDown);
  }

  _getCanvasCoords(event) {
    const rect = this.canvas.getBoundingClientRect();
    return {
      x: event.clientX - rect.left,
      y: event.clientY - rect.top,
    };
  }

  _getLogicalSize() {
    const dpr = window.devicePixelRatio || 1;
    return {
      width: this.canvas.width / dpr,
      height: this.canvas.height / dpr,
    };
  }

  /**
   * Находит существующий узел под курсором или в клетке региона,
   * либо создаёт новый узел в центре нажатого региона.
   */
  _resolveTargetNode(mouseX, mouseY) {
    // 1. Сначала проверяем прямое попадание в существующий узел
    if (this.editor) {
      const findNode = this.editor.getNodeAt ?? this.editor._getNodeAt;
      const hitNode = findNode.call(this.editor, mouseX, mouseY);
      if (hitNode) return hitNode;
    }

    // 2. Определяем регион сетки под курсором
    const hitRegion = this.view.getRegionAtCoordinates(mouseX, mouseY);
    if (!hitRegion) return null;

    // 3. Если в этом регионе уже есть узел — прикрепляемся к нему, иначе создаём новый
    const existingNode = this.networkModel.getNodeByGridCoords(
      hitRegion.gridX,
      hitRegion.gridY,
    );
    if (existingNode) return existingNode;

    return this.networkModel.addNode(hitRegion.gridX, hitRegion.gridY);
  }

  handleMouseDown(event) {
    // Работаем только в режиме "Маршруты" по левой кнопке мыши
    if (this.state.mode !== "route_edit" || event.button !== 0) return;

    const coords = this._getCanvasCoords(event);
    this.currentMousePos = coords;

    const targetNode = this._resolveTargetNode(coords.x, coords.y);
    if (!targetNode) return;

    const activeRouteId = this.state.activeRouteId;

    // Сценарий А: Маршрут ещё не начат — создаём новый и ставим первую остановку
    if (activeRouteId === null || activeRouteId === undefined) {
      const newRoute = this.createNewRoute(this.state.selectedTransportType);
      if (newRoute) {
        this.addStopToActiveRoute(targetNode.id);
        this.view.render();
      }
      return;
    }

    const currentRoute = this.networkModel.getLineById(activeRouteId);
    if (!currentRoute) {
      this.state.setActiveRouteId(null);
      return;
    }

    const lastStopId = currentRoute.stops[currentRoute.stops.length - 1];

    // Сценарий Б: Кликнули по последней добавленной остановке — завершаем маршрут
    if (lastStopId !== undefined && Number(lastStopId) === Number(targetNode.id)) {
      this.finishActiveRoute();
      return;
    }

    // Сценарий В: Добавляем следующую остановку в активный маршрут
    this.addStopToActiveRoute(targetNode.id);
    this.view.render();
  }

  handleMouseMove(event) {
    if (this.state.mode !== "route_edit" || this.state.activeRouteId === null) {
      return;
    }

    this.currentMousePos = this._getCanvasCoords(event);
    this.view.render();
    this._drawPreviewSegment();
  }

  handleKeyDown(event) {
    if (this.state.mode !== "route_edit" || this.state.activeRouteId === null) {
      return;
    }

    if (event.key === "Escape" || event.key === "Enter") {
      this.finishActiveRoute();
    } else if (event.key === "Backspace" || event.key === "z" && (event.metaKey || event.ctrlKey)) {
      this.removeLastStopFromActiveRoute();
      this.view.render();
    }
  }

  /**
   * Завершает построение текущего маршрута.
   * Если в маршруте осталась всего 1 остановка, удаляет незавершённый маршрут.
   */
  finishActiveRoute() {
    const activeRouteId = this.state.activeRouteId;
    if (activeRouteId === null) return;

    const currentRoute = this.networkModel.getLineById(activeRouteId);

    // Линия из 1 остановки не имеет перегонов — очищаем её, чтобы не мешала модели
    if (currentRoute && currentRoute.stops.length < 2) {
      const idx = this.networkModel.lines.findIndex((l) => l.id === activeRouteId);
      if (idx !== -1) {
        this.networkModel.lines.splice(idx, 1);
        this.networkModel.notify(true);
      }
      console.log(`[Route] Маршрут ID ${activeRouteId} отменён (менее 2 остановок).`);
    } else {
      console.log(`[Route] Построение маршрута ID ${activeRouteId} завершено.`);
    }

    this.currentMousePos = null;
    this.state.setActiveRouteId(null);
    this.state.setSelectedObject(null);
    this.view.render();
  }

  /**
   * Рисует пунктирную линию от последней остановки маршрута до курсора мыши.
   */
  _drawPreviewSegment() {
    if (!this.currentMousePos || this.state.activeRouteId === null) return;

    const currentRoute = this.networkModel.getLineById(this.state.activeRouteId);
    if (!currentRoute || currentRoute.stops.length === 0) return;

    const lastStopId = currentRoute.stops[currentRoute.stops.length - 1];
    const lastNode = this.networkModel.getNodeById(lastStopId);
    if (!lastNode) return;

    const nodes = this.networkModel.nodes;
    const { width, height } = this._getLogicalSize();
    const transform = this.view.createTransform(nodes, width, height);
    const startPos = transform(lastNode);

    const ctx = this.view.ctx;
    const strokeColor =
      this.state.transportPalette[currentRoute.type] ?? "#2563eb";

    ctx.save();
    ctx.strokeStyle = strokeColor;
    ctx.lineWidth = 2.5;
    ctx.setLineDash([6, 6]);
    ctx.beginPath();
    ctx.moveTo(startPos.x, startPos.y);
    ctx.lineTo(this.currentMousePos.x, this.currentMousePos.y);
    ctx.stroke();
    ctx.restore();
  }

  // =====================================================
  // МЕТОДЫ УПРАВЛЕНИЯ МОДЕЛЬЮ МАРШРУТА
  // =====================================================

  createNewRoute(transportType = this.state.selectedTransportType) {
    const newRoute = this.networkModel.createEmptyLine(transportType);
    if (!newRoute) return null;

    this.state.setActiveRouteId(newRoute.id);
    this.state.setSelectedObject(`route_${newRoute.id}`);
    return newRoute;
  }

  addStopToActiveRoute(nodeId) {
    const activeRouteId = this.state.activeRouteId;
    if (activeRouteId === null || activeRouteId === undefined) return false;

    const currentRoute = this.networkModel.getLineById(activeRouteId);
    if (!currentRoute) return false;

    if (currentRoute.stops.length === 0) {
      const node = this.networkModel.getNodeById(nodeId);
      if (!node) return false;

      currentRoute.stops.push(Number(nodeId));
      console.log(`[Route] В маршрут ${activeRouteId} добавлена начальная остановка: ${nodeId}.`);
      this.networkModel.notify(true);
      return true;
    }

    return this.networkModel.addStopToLine(activeRouteId, nodeId);
  }

  removeLastStopFromActiveRoute() {
    const activeRouteId = this.state.activeRouteId;
    if (activeRouteId === null || activeRouteId === undefined) return null;

    const removed = this.networkModel.removeLastStopFromLine(activeRouteId);
    const currentRoute = this.networkModel.getLineById(activeRouteId);

    // Если удалили последнюю оставшуюся остановку — сбрасываем активный маршрут
    if (currentRoute && currentRoute.stops.length === 0) {
      this.finishActiveRoute();
    }

    return removed;
  }

  setActiveRoute(routeId) {
    const route = this.networkModel.getLineById(routeId);
    if (!route) return;

    this.state.setActiveRouteId(route.id);
    this.state.setSelectedObject(`route_${route.id}`);
  }
}
