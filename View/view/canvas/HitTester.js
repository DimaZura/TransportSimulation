/**
 * HitTester.js
 * Обратное преобразование экранных координат мыши (пикселей)
 * в индексы ячеек сетки агломерации и определение объектов под курсором.
 */

import { computeGridProjection } from "./GridGeometry.js";

export class HitTester {
  /**
   * Находит регион агломерации по экранным координатам мыши.
   * @param {number} mouseX - Координата X курсора относительно Canvas
   * @param {number} mouseY - Координата Y курсора относительно Canvas
   * @param {Object} aggConfig - Конфигурация агломерации (width, height, regions)
   * @param {number} canvasWidth - Логическая ширина холста
   * @param {number} canvasHeight - Логическая высота холста
   * @param {number} padding - Внутренний отступ холста
   * @returns {{ region: Object, index: number, gridX: number, gridY: number } | null}
   */
  getRegionAt(mouseX, mouseY, aggConfig, canvasWidth, canvasHeight, padding) {
    if (
      !aggConfig ||
      aggConfig.width <= 0 ||
      aggConfig.height <= 0 ||
      !Array.isArray(aggConfig.regions)
    ) {
      return null;
    }

    const { width: aggWidth, height: aggHeight, regions } = aggConfig;
    const { cellSize, originX, originY } = computeGridProjection(
      aggWidth,
      aggHeight,
      canvasWidth,
      canvasHeight,
      padding,
    );

    if (cellSize <= 0) return null;

    const gridX = Math.floor((mouseX - originX) / cellSize);
    const gridY = Math.floor((mouseY - originY) / cellSize);

    if (gridX < 0 || gridX >= aggWidth || gridY < 0 || gridY >= aggHeight) {
      return null;
    }

    const index = gridY * aggWidth + gridX;
    const region = regions[index];

    if (!region) {
      return null;
    }

    return {
      region,
      index,
      gridX,
      gridY,
    };
  }
}
