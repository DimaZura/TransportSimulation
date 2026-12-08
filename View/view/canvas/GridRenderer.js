/**
 * GridRenderer.js
 * Класс отвечает за отрисовку фоновой сетки агломерации на HTML5 Canvas.
 */

const REGION_TYPE = Object.freeze({
  RESIDENTIAL: 0,
  WORKING: 1,
  EDUCATIONAL: 2,
});

const DEFAULT_COLORS = Object.freeze({
  working: "rgba(239, 68, 68, 0.2)",      // Красный для рабочих зон
  residential: "rgba(34, 197, 94, 0.2)",  // Зелёный для жилых зон
  educational: "rgba(59, 130, 246, 0.2)", // Синий для образовательных зон
  border: "rgba(16, 24, 40, 0.12)",       // Цвет границ клеток
});

export class GridRenderer {
  /**
   * @param {CanvasRenderingContext2D} ctx - Контекст рисования Canvas
   * @param {Object} [colors] - Переопределение цветовой палитры (опционально)
   */
  constructor(ctx, colors = {}) {
    this.ctx = ctx;
    this.colors = { ...DEFAULT_COLORS, ...colors };
  }

  /**
   * Вычисляет параметры проекции сетки на экран (масштаб и отступы) один раз за кадр.
   */
  _computeGridMetrics(aggWidth, aggHeight, canvasWidth, canvasHeight, padding) {
    const availW = Math.max(canvasWidth - 2 * padding, 1);
    const availH = Math.max(canvasHeight - 2 * padding, 1);
    const cellSize = Math.min(availW / aggWidth, availH / aggHeight);

    return {
      cellSize,
      originX: padding + (availW - aggWidth * cellSize) / 2,
      originY: padding + (availH - aggHeight * cellSize) / 2,
    };
  }

  /**
   * Определяет цвет заливки клетки по доминирующему типу мест в регионе.
   */
  _getRegionFillColor(places) {
    if (!places) return null;

    const residential = places[REGION_TYPE.RESIDENTIAL] ?? 0;
    const working = places[REGION_TYPE.WORKING] ?? 0;
    const educational = places[REGION_TYPE.EDUCATIONAL] ?? 0;

    const maxPlaces = Math.max(residential, working, educational);
    if (maxPlaces <= 0) return null;

    if (working === maxPlaces && working > residential && working > educational) {
      return this.colors.working;
    }
    if (residential === maxPlaces && residential > working && residential > educational) {
      return this.colors.residential;
    }
    if (educational === maxPlaces && educational > working && educational > residential) {
      return this.colors.educational;
    }

    return null;
  }

  /**
   * Основной метод отрисовки сетки агломерации.
   */
  draw(aggConfig, width, height, padding) {
    if (
      !aggConfig ||
      !aggConfig.width ||
      !aggConfig.height ||
      !Array.isArray(aggConfig.regions)
    ) {
      return;
    }

    const { width: aggWidth, height: aggHeight, regions } = aggConfig;
    const { cellSize, originX, originY } = this._computeGridMetrics(
      aggWidth,
      aggHeight,
      width,
      height,
      padding,
    );

    const ctx = this.ctx;
    ctx.save();
    ctx.strokeStyle = this.colors.border;
    ctx.lineWidth = 1;

    for (let i = 0; i < regions.length; i++) {
      const region = regions[i];
      const gridX = i % aggWidth;
      const gridY = Math.floor(i / aggWidth);

      const screenX = originX + gridX * cellSize;
      const screenY = originY + gridY * cellSize;

      const fillColor = this._getRegionFillColor(region.places);
      if (fillColor) {
        ctx.fillStyle = fillColor;
        ctx.fillRect(screenX, screenY, cellSize, cellSize);
      }

      // Границу рисуем для всех клеток агломерации, включая пустые/смешанные
      ctx.strokeRect(screenX, screenY, cellSize, cellSize);
    }

    ctx.restore();
  }
}
