/**
 * NetworkModel.js
 * Модель транспортной сети.
 * Отвечает за узлы, линии и проверку целостности данных.
 */

const DEFAULT_CAPACITY = Object.freeze({
  0: 0,
  1: 0,
  2: 0,
  3: 0,
  4: 0,
});

export class NetworkModel {
  constructor() {
    this.nodes = []; // [{ id, x, y, capacity: { 0..4 } }]
    this.lines = []; // [{ id, type, stops: [] }]
    this.listeners = new Set();
  }

  // =====================================================
  // ПОДПИСКИ НА ИЗМЕНЕНИЯ
  // =====================================================

  subscribe(listener) {
    if (typeof listener !== "function") {
      throw new TypeError("Подписчик должен быть функцией.");
    }

    this.listeners.add(listener);

    return () => {
      this.listeners.delete(listener);
    };
  }

  /**
   * Уведомляет подписчиков об обновлении модели.
   * @param {boolean} isMutation — true, если данные были изменены пользователем (требуется сохранение).
   */
  notify(isMutation = false) {
    for (const listener of [...this.listeners]) {
      try {
        listener({ isMutation });
      } catch (error) {
        console.error("[Model] Ошибка подписчика:", error);
      }
    }
  }

  // =====================================================
  // ЗАГРУЗКА ДАННЫХ
  // =====================================================

  setRawData(networkConfig) {
    if (
      !networkConfig ||
      !Array.isArray(networkConfig.nodes) ||
      !Array.isArray(networkConfig.lines)
    ) {
      console.warn("[Model] Некорректная конфигурация сети.");
      return false;
    }

    try {
      const nodes = networkConfig.nodes.map((node) => {
        const id = Number(node.id);
        const x = Number(node.x);
        const y = Number(node.y);

        if (
          !Number.isInteger(id) ||
          id < 0 ||
          !Number.isFinite(x) ||
          !Number.isFinite(y)
        ) {
          throw new Error(`Некорректный узел: ${JSON.stringify(node)}`);
        }

        return {
          ...node,
          id,
          x,
          y,
          // Гарантируем наличие всех 5 ключей транспорта для валидации в VC.ts
          capacity: {
            ...DEFAULT_CAPACITY,
            ...(node.capacity ?? {}),
          },
        };
      });

      const lines = networkConfig.lines.map((line) => {
        const id = Number(line.id);
        const type = Number(line.type);

        if (
          !Number.isInteger(id) ||
          id < 0 ||
          !Number.isInteger(type) ||
          type < 0 ||
          type > 4 ||
          !Array.isArray(line.stops)
        ) {
          throw new Error(`Некорректная линия: ${JSON.stringify(line)}`);
        }

        return {
          ...line,
          id,
          type,
          stops: line.stops.map((stopId) => {
            const value = Number(stopId);

            if (!Number.isInteger(value) || value < 0) {
              throw new Error(`Некорректный ID остановки: ${stopId}`);
            }

            return value;
          }),
        };
      });

      this._assertUniqueIds(nodes, "узлов");
      this._assertUniqueIds(lines, "линий");

      const nodeIds = new Set(nodes.map((node) => node.id));

      for (const line of lines) {
        for (const stopId of line.stops) {
          if (!nodeIds.has(stopId)) {
            throw new Error(
              `Линия ${line.id} ссылается на отсутствующий узел ${stopId}.`,
            );
          }
        }
      }

      this.nodes = nodes;
      this.lines = lines;

      this.show();

      // Первичная загрузка файла — это не несохранённая правка (isMutation = false)
      this.notify(false);
      return true;
    } catch (error) {
      console.error("[Model] Не удалось загрузить сеть:", error);
      return false;
    }
  }

  _assertUniqueIds(items, description) {
    const ids = items.map((item) => item.id);

    if (new Set(ids).size !== ids.length) {
      throw new Error(`Обнаружены повторяющиеся ID ${description}.`);
    }
  }

  // =====================================================
  // ПОИСК УЗЛОВ И ЛИНИЙ
  // =====================================================

  getNodeById(id) {
    const numericId = Number(id);
    return this.nodes.find((node) => node.id === numericId) ?? null;
  }

  getNodeByGridCoords(x, y) {
    const gx = Number(x);
    const gy = Number(y);
    return this.nodes.find((node) => node.x === gx && node.y === gy) ?? null;
  }

  getLineById(id) {
    const numericId = Number(id);
    return this.lines.find((line) => line.id === numericId) ?? null;
  }

  // =====================================================
  // ДОБАВЛЕНИЕ УЗЛА
  // =====================================================

  addNode(x, y, capacity = {}) {
    const gx = Number(x);
    const gy = Number(y);

    if (!Number.isInteger(gx) || !Number.isInteger(gy)) {
      console.warn("[Model] Координаты узла должны быть целыми числами.");
      return null;
    }

    const existingNode = this.getNodeByGridCoords(gx, gy);
    if (existingNode) {
      return existingNode;
    }

    const newId =
      this.nodes.length > 0
        ? Math.max(...this.nodes.map((node) => node.id)) + 1
        : 0;

    const newNode = {
      id: newId,
      x: gx,
      y: gy,
      capacity: {
        ...DEFAULT_CAPACITY,
        ...capacity,
      },
    };

    this.nodes.push(newNode);
    console.log(`[Model] Добавлен узел ${newId} на (${gx}, ${gy}).`);

    this.notify(true);
    return newNode;
  }

  // =====================================================
  // ПРОВЕРКА ПЕРЕГОНА И СОЗДАНИЕ ЛИНИИ
  // =====================================================

  hasSegment(fromId, toId, transportType) {
    const from = Number(fromId);
    const to = Number(toId);
    const type = Number(transportType);

    return this.lines.some((line) => {
      if (line.type !== type || !Array.isArray(line.stops)) {
        return false;
      }

      for (let i = 0; i < line.stops.length - 1; i++) {
        const a = Number(line.stops[i]);
        const b = Number(line.stops[i + 1]);

        if ((a === from && b === to) || (a === to && b === from)) {
          return true;
        }
      }

      return false;
    });
  }

  addLineConnection(fromId, toId, transportType = 0) {
    const from = Number(fromId);
    const to = Number(toId);
    const type = Number(transportType);

    if (
      !Number.isInteger(from) ||
      !Number.isInteger(to) ||
      !Number.isInteger(type) ||
      type < 0 ||
      type > 4
    ) {
      console.error("[Model] Некорректные параметры линии.");
      return null;
    }

    if (from === to) {
      console.warn("[Model] Нельзя соединить узел с самим собой.");
      return null;
    }

    if (!this.getNodeById(from) || !this.getNodeById(to)) {
      console.warn("[Model] Один из узлов не существует.");
      return null;
    }

    if (this.hasSegment(from, to, type)) {
      console.warn(
        `[Model] Перегон ${from} ↔ ${to} типа ${type} уже существует.`,
      );
      return null;
    }

    const newId =
      this.lines.length > 0
        ? Math.max(...this.lines.map((line) => line.id)) + 1
        : 0;

    const newLine = {
      id: newId,
      type,
      stops: [from, to],
    };

    this.lines.push(newLine);
    console.log(`[Model] Создана линия ${newId}: ${from} ➔ ${to}.`);

    this.notify(true);
    return newLine;
  }

  // =====================================================
  // ДОБАВЛЕНИЕ ОСТАНОВКИ В ЛИНИЮ
  // =====================================================

  addStopToLine(lineId, nodeId) {
    const id = Number(lineId);
    const stopId = Number(nodeId);

    const line = this.getLineById(id);

    if (!line) {
      console.warn(`[Model] Линия ${id} не найдена.`);
      return false;
    }

    if (!this.getNodeById(stopId)) {
      console.warn(`[Model] Узел ${stopId} не найден.`);
      return false;
    }

    const lastStop = Number(line.stops[line.stops.length - 1]);

    if (lastStop === stopId) {
      console.warn(
        `[Model] Узел ${stopId} уже является последней остановкой линии.`,
      );
      return false;
    }

    if (this.hasSegment(lastStop, stopId, line.type)) {
      console.warn(
        `[Model] Перегон ${lastStop} ↔ ${stopId} типа ${line.type} уже существует.`,
      );
      return false;
    }

    line.stops.push(stopId);
    console.log(`[Model] В линию ${id} добавлен узел ${stopId}.`);

    this.notify(true);
    return true;
  }


  /**
   * Создаёт новую линию (маршрут) заданного типа транспорта.
   */
  createEmptyLine(transportType = 0) {
    const type = Number(transportType);

    if (!Number.isInteger(type) || type < 0 || type > 4) {
      console.error("[Model] Некорректный тип транспорта:", transportType);
      return null;
    }

    const newId =
      this.lines.length > 0
        ? Math.max(...this.lines.map((line) => line.id)) + 1
        : 0;

    const newLine = {
      id: newId,
      type,
      stops: [],
    };

    this.lines.push(newLine);
    console.log(`[Model] Создан пустой маршрут ID: ${newId}, тип: ${type}.`);

    this.notify(true);
    return newLine;
  }

  /**
   * Удаляет последнюю остановку из указанной линии.
   */
  removeLastStopFromLine(lineId) {
    const line = this.getLineById(lineId);
    if (!line || line.stops.length === 0) return null;

    const removedStopId = line.stops.pop();
    console.log(`[Model] Из линии ${line.id} удалена остановка ${removedStopId}.`);

    this.notify(true);
    return removedStopId;
  }


  // =====================================================
  // ОТЛАДОЧНЫЙ ВЫВОД
  // =====================================================

  show() {
    console.groupCollapsed(
      `--- ТРАНСПОРТНАЯ СЕТЬ (Узлов: ${this.nodes.length}, Линий: ${this.lines.length}) ---`,
    );

    for (const node of this.nodes) {
      console.log(`Узел ID ${node.id} | Координаты: (${node.x}, ${node.y})`);
    }

    for (const line of this.lines) {
      console.log(
        `Линия ID ${line.id} | Тип: ${line.type} | ` +
          `Остановок: ${line.stops.length} | ` +
          `[${line.stops.join(" ➔ ")}]`,
      );
    }

    console.groupEnd();
  }
}
