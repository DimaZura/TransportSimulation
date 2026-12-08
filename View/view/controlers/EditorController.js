/**
 * EditorController.js
 * Контроллер интерактивного взаимодействия и редактирования транспортной сети.
 */

const NODE_HIT_RADIUS_PX = 10;

export class EditorController {
  /**
   * @param {View} view - Экземпляр главного класса View
   * @param {NetworkModel} networkModel - Модель транспортной сети
   * @param {EditorState} editorState - Модель состояния редактора
   */
  constructor(view, networkModel, editorState) {
    this.view = view;
    this.canvas = view.canvas;
    this.networkModel = networkModel;
    this.editorState = editorState;

    this.dragStartNode = null;
    this.currentMousePos = { x: 0, y: 0 };

    // Привязываем обработчики для возможности корректной отписки в destroy()
    this._onMouseDown = (e) => this.handleMouseDown(e);
    this._onMouseMove = (e) => this.handleMouseMove(e);
    this._onMouseUp = (e) => this.handleMouseUp(e);

    this.initEvents();
  }

  initEvents() {
    this.canvas.addEventListener("mousedown", this._onMouseDown);
    this.canvas.addEventListener("mousemove", this._onMouseMove);
    this.canvas.addEventListener("mouseup", this._onMouseUp);
  }

  destroy() {
    this.canvas.removeEventListener("mousedown", this._onMouseDown);
    this.canvas.removeEventListener("mousemove", this._onMouseMove);
    this.canvas.removeEventListener("mouseup", this._onMouseUp);
  }

  /**
   * Переключение режима работы редактора
   * @param {"select" | "create_line" | "route_edit"} mode
   */
  setMode(mode) {
    this.editorState.setMode(mode);
  }

  /** Возвращает координаты курсора относительно левого верхнего угла canvas */
  _getCanvasCoords(event) {
    const rect = this.canvas.getBoundingClientRect();
    return {
      x: event.clientX - rect.left,
      y: event.clientY - rect.top,
    };
  }

  /** Возвращает логические размеры canvas (без учёта devicePixelRatio) */
  _getLogicalSize() {
    const dpr = window.devicePixelRatio || 1;
    return {
      width: this.canvas.width / dpr,
      height: this.canvas.height / dpr,
    };
  }

  /**
   * Поиск ближайшего транспортного узла под курсором мыши в пределах NODE_HIT_RADIUS_PX
   */
  _getNodeAt(mouseX, mouseY) {
    const nodes = this.networkModel.nodes;
    if (!Array.isArray(nodes) || nodes.length === 0) return null;

    const { width, height } = this._getLogicalSize();
    const transform = this.view.createTransform(nodes, width, height);

    let closestNode = null;
    let minDistance = NODE_HIT_RADIUS_PX;

    for (const node of nodes) {
      const p = transform(node);
      const distance = Math.hypot(p.x - mouseX, p.y - mouseY);

      if (distance <= minDistance) {
        minDistance = distance;
        closestNode = node;
      }
    }

    return closestNode;
  }

  handleMouseDown(event) {
    if (this.editorState.mode !== "create_line") return;

    const { x, y } = this._getCanvasCoords(event);
    const clickedNode = this._getNodeAt(x, y);

    if (clickedNode) {
      this.dragStartNode = clickedNode;
      this.currentMousePos = { x, y };
      this.editorState.setSelectedObject(clickedNode.id);
      this.editorState.setActiveOperation("drawing_segment");
    }
  }

  handleMouseMove(event) {
    if (
      this.editorState.activeOperation !== "drawing_segment" ||
      !this.dragStartNode
    ) {
      return;
    }

    this.currentMousePos = this._getCanvasCoords(event);

    this.view.render();
    this._drawTemporaryLine();
  }

  handleMouseUp(event) {
    if (
      this.editorState.activeOperation !== "drawing_segment" ||
      !this.dragStartNode
    ) {
      return;
    }

    const { x, y } = this._getCanvasCoords(event);
    let targetNode = this._getNodeAt(x, y);

    // 1. Если отпустили мышь над пустой областью — находим клетку сетки и создаём (или берём) узел
    if (!targetNode) {
      const hitRegion = this.view.getRegionAtCoordinates(x, y);
      if (hitRegion) {
        // NetworkModel.addNode сам вернёт существующий узел, если клетка уже занята
        targetNode = this.networkModel.addNode(hitRegion.gridX, hitRegion.gridY);
      }
    }

    // 2. Создаём новую линию или продолжаем существующую того же типа
    if (targetNode && targetNode.id !== this.dragStartNode.id) {
      this._connectNodes(this.dragStartNode.id, targetNode.id);
    } else {
      console.log("[Editor] Создание транспортной связи отменено.");
    }

    // 3. Сбрасываем состояние операции (setMode автоматически очистит activeOperation и перерисует UI)
    this.dragStartNode = null;
    this.editorState.setMode("select");
  }

  /**
   * Соединяет два узла: продлевает линию, заканчивающуюся в fromId, либо создаёт новую
   */
  _connectNodes(fromId, toId) {
    const transportType = Number(this.editorState.selectedTransportType ?? 0);

    const existingLine = this.networkModel.lines.find(
      (line) =>
        Number(line.type) === transportType &&
        line.stops.length > 0 &&
        Number(line.stops[line.stops.length - 1]) === Number(fromId),
    );

    if (existingLine) {
      const extended = this.networkModel.addStopToLine(existingLine.id, toId);
      if (extended) {
        console.log(`[Editor] Линия ID ${existingLine.id} продлена до узла ${toId}.`);
      }
    } else {
      const newLine = this.networkModel.addLineConnection(fromId, toId, transportType);
      if (newLine) {
        console.log(`[Editor] Создана новая линия ID ${newLine.id}.`);
      }
    }
  }

  /**
   * Рисует пунктирную линию от начального узла до курсора во время перетаскивания
   */
  _drawTemporaryLine() {
    const nodes = this.networkModel.nodes;
    if (!nodes || nodes.length === 0) return;

    const { width, height } = this._getLogicalSize();
    const transform = this.view.createTransform(nodes, width, height);

    const startPos = transform(this.dragStartNode);
    const ctx = this.view.ctx;
    const strokeColor =
      this.editorState.transportPalette[this.editorState.selectedTransportType] ?? "#2563eb";

    ctx.save();
    ctx.strokeStyle = strokeColor;
    ctx.lineWidth = 2;
    ctx.setLineDash([6, 4]);
    ctx.beginPath();
    ctx.moveTo(startPos.x, startPos.y);
    ctx.lineTo(this.currentMousePos.x, this.currentMousePos.y);
    ctx.stroke();
    ctx.restore();
  }
}
