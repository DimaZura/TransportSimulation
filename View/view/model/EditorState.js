/**
 * EditorState.js
 * Класс-модель состояния интерфейса редактора.
 * Хранит текущий режим работы, выбранные объекты, флаг несохранённых изменений
 * и активные низкоуровневые операции мыши.
 */

export const TRANSPORT_PALETTE = Object.freeze({
  0: "#4b5563", // Road (Автодорога) — Серый асфальт
  1: "#f97316", // Train (Поезд) — Оранжевый
  2: "#a855f7", // Metro (Метро) — Фиолетовый
  3: "#2563eb", // Bus (Автобус) — Синий
  4: "#10b981", // Walk (Пешеходный маршрут) — Зелёный
});

export class EditorState {
  constructor() {
    this.mode = "select";           // Текущий режим: "select", "create_line", "route_edit"
    this.selectedObjectId = null;   // ID выбранного на карте объекта (узел, регион, линия)
    this.activeOperation = null;    // Текущее действие мыши: "dragging_node", "drawing_segment", "panning", null

    // Специфичные для маршрутов параметры
    this.activeRouteId = null;      // ID редактируемого сейчас маршрута
    this.selectedTransportType = 3; // Текущий выбранный тип транспорта (по умолчанию 3 = Bus)

    // Флаг наличия несохранённых изменений в сети
    this.isDirty = false;
    // Директория открытого проекта агломерации
    this.projectDirectory = null;

    // Подписчики на изменения состояния редактора (Set защищает от дублей)
    this.listeners = new Set();

    // Сохраняем ссылку для обратной совместимости с рендерерами
    this.transportPalette = TRANSPORT_PALETTE;
  }

  /**
   * Подписка на обновление состояния.
   * Возвращает функцию для удобной отписки.
   */
  subscribe(listener) {
    this.listeners.add(listener);
    return () => this.listeners.delete(listener);
  }

  /** Уведомление всех подписчиков */
  notify() {
    for (const listener of [...this.listeners]) {
      listener(this);
    }
  }

  /** Сбрасывает временный контекст выделения и операций мыши */
  _clearInteractionContext() {
    this.selectedObjectId = null;
    this.activeOperation = null;
    this.activeRouteId = null;
  }

  /**
   * Смена текущего режима работы редактора с автоматическим сбросом контекста
   * @param {"select" | "create_line" | "route_edit"} newMode
   */
  setMode(newMode) {
    if (this.mode === newMode) return;

    this.mode = newMode;
    this._clearInteractionContext();
    this.notify();
  }

  /**
   * Выбор типа транспорта для новых линий
   * @param {number} transportType
   */
  setTransportType(transportType) {
    if (this.selectedTransportType === transportType) return;

    this.selectedTransportType = transportType;
    this.notify();
  }

  /**
   * Установка флага несохранённых изменений
   * @param {boolean} dirty
   */
  setDirty(dirty) {
    if (this.isDirty === dirty) return;

    this.isDirty = dirty;
    this.notify();
  }

  /**
   * Устанавливает путь к директории проекта (в которой лежат agg.txt и network.txt)
   * и сбрасывает контекст предыдущей карты.
   * @param {string | null} dirPath
   */
  setProjectDirectory(dirPath) {
    if (this.projectDirectory === dirPath) return;

    this.projectDirectory = dirPath;
    this.isDirty = false;
    this._clearInteractionContext();
    this.notify();
  }

  /**
   * Выделение объекта в интерфейсе
   * @param {string | number | null} objectId
   */
  setSelectedObject(objectId) {
    if (this.selectedObjectId === objectId) return;

    this.selectedObjectId = objectId;
    this.notify();
  }

  /**
   * Установка текущей низкоуровневой операции
   * @param {"dragging_node" | "drawing_segment" | "panning" | null} operation
   */
  setActiveOperation(operation) {
    if (this.activeOperation === operation) return;

    this.activeOperation = operation;
    this.notify();
  }

  /**
   * Установка активной редактируемой линии маршрута
   * @param {number | null} routeId
   */
  setActiveRouteId(routeId) {
    if (this.activeRouteId === routeId) return;

    this.activeRouteId = routeId;
    this.notify();
  }
}
