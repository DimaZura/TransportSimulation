/**
 * GridGeometry.js
 * Единая математика проекции сетки агломерации на экранные координаты Canvas.
 */
export function computeGridProjection(aggWidth, aggHeight, canvasWidth, canvasHeight, padding) {
  const availW = Math.max(canvasWidth - 2 * padding, 1);
  const availH = Math.max(canvasHeight - 2 * padding, 1);
  const cellSize = Math.min(availW / aggWidth, availH / aggHeight);

  return {
    cellSize,
    originX: padding + (availW - aggWidth * cellSize) / 2,
    originY: padding + (availH - aggHeight * cellSize) / 2,
  };
}
