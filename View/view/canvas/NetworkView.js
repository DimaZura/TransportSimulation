/**
 * NetworkView.js
 * Визуализирует узлы и линии. Разделяет параллельные линии смещением (offset),
 * позволяя видеть сразу несколько цветов на одном перегоне.
 */

import { TRANSPORT_PALETTE } from "../model/EditorState.js";

export class NetworkView {
  constructor(ctx, editorState) {
    this.ctx = ctx;
    this.editorState = editorState;
    this.transportPalette = editorState?.transportPalette ?? TRANSPORT_PALETTE;

    this.styles = {
      node: {
        radius: 5,
        selectedRadius: 7.5,
        fill: "#1d2939",
        selectedFill: "#2563eb",
        stroke: "#ffffff",
        selectedStroke: "#93c5fd",
        lineWidth: 1.5,
        font: "11px sans-serif",
        textColor: "#344054",
      },
      line: {
        lineWidth: 2.5,
        activeLineWidth: 4,
        lineJoin: "round",
        lineCap: "round",
      },
    };

    // Расстояние между параллельными линиями в пикселях
    this.offsetStep = 3.5;
  }

  draw(networkModel, transform, editorState = this.editorState, resultModel = null, aggConfig = null) {
    if (!networkModel || !Array.isArray(networkModel.nodes) || networkModel.nodes.length === 0) {
      return;
    }

    const screenPosById = new Map();
    for (const node of networkModel.nodes) {
      screenPosById.set(Number(node.id), transform(node));
    }

    this.drawLines(networkModel.lines ?? [], screenPosById, editorState);

    if (resultModel?.hasData) {
      this.drawStopWorkloads(networkModel.nodes, screenPosById, resultModel, aggConfig);
    }

    this.drawNodes(networkModel.nodes, screenPosById, editorState);
  }

    /**
   * Отрисовывает тепловой ореол и числовой бейдж загруженности вокруг узлов.
   */
  drawStopWorkloads(nodes, screenPosById, resultModel, aggConfig) {
    const ctx = this.ctx;
    const aggWidth = aggConfig?.width ?? 0;

    ctx.save();
    ctx.font = "bold 11px sans-serif";
    ctx.textAlign = "center";
    ctx.textBaseline = "middle";

    for (const node of nodes) {
      const p = screenPosById.get(Number(node.id));
      if (!p) continue;

      // Определяем regionId по координатам клетки узла (или напрямую по ID узла, если сетка не задана)
      let regionId = Number(node.id);
      if (aggWidth > 0 && Array.isArray(aggConfig?.regions)) {
        const idx = Number(node.y) * aggWidth + Number(node.x);
        if (aggConfig.regions[idx]) {
          regionId = aggConfig.regions[idx].id;
        }
      }

      const workload = resultModel.getWorkloadAt(regionId);
      if (workload <= 0) continue;

      // Нормализуем нагрузку от 0 до 1 и переводим в цвет от зелёного (120°) к красному (0°)
      const ratio = Math.min(workload / Math.max(resultModel.maxWorkload, 1), 1);
      const hue = Math.round((1 - ratio) * 120);
      const radius = 12 + ratio * 14;

      // 1. Полупрозрачный тепловой круг
      ctx.beginPath();
      ctx.arc(p.x, p.y, radius, 0, Math.PI * 2);
      ctx.fillStyle = `hsla(${hue}, 85%, 50%, 0.28)`;
      ctx.fill();
      ctx.lineWidth = 1.5;
      ctx.strokeStyle = `hsla(${hue}, 85%, 42%, 0.75)`;
      ctx.stroke();

      // 2. Бейдж с точным значением нагрузки под узлом
      const label = String(workload);
      const textWidth = ctx.measureText(label).width;
      const badgeW = Math.max(textWidth + 10, 20);
      const badgeH = 16;
      const badgeY = p.y + 14;

      ctx.fillStyle = `hsl(${hue}, 80%, 38%)`;
      ctx.beginPath();
      ctx.roundRect(p.x - badgeW / 2, badgeY - badgeH / 2, badgeW, badgeH, 8);
      ctx.fill();

      ctx.fillStyle = "#ffffff";
      ctx.fillText(label, p.x, badgeY + 0.5);
    }

    ctx.restore();
  }


  /**
   * Подсчитывает количество параллельных сегментов на каждом перегоне
   * и назначает каждому сегменту свой порядковый индекс смещения.
   */
  _buildSegmentLayout(lines) {
    const segmentGroups = new Map();
    const indexBySegmentKey = new Map();

    for (const line of lines) {
      const stops = Array.isArray(line.stops) ? line.stops : [];
      if (stops.length < 2) continue;

      for (let i = 0; i < stops.length - 1; i++) {
        const a = Number(stops[i]);
        const b = Number(stops[i + 1]);
        const canonicalKey = `${Math.min(a, b)}-${Math.max(a, b)}`;
        const instanceKey = `${line.id}-${i}`;

        if (!segmentGroups.has(canonicalKey)) {
          segmentGroups.set(canonicalKey, []);
        }

        const group = segmentGroups.get(canonicalKey);
        if (!group.includes(instanceKey)) {
          group.push(instanceKey);
          indexBySegmentKey.set(instanceKey, group.length - 1);
        }
      }
    }

    return { segmentGroups, indexBySegmentKey };
  }

  /** Вычисляет вектор перпендикулярного смещения для параллельной нити */
  _computeParallelOffset(pFrom, pTo, idFrom, idTo, index, total) {
    if (total <= 1) return { x: 0, y: 0 };

    // Каноническое направление вектора (от меньшего ID к большему)
    // гарантирует, что встречные линии не наложатся друг на друга
    const dx = idFrom < idTo ? pTo.x - pFrom.x : pFrom.x - pTo.x;
    const dy = idFrom < idTo ? pTo.y - pFrom.y : pFrom.y - pTo.y;
    const len = Math.hypot(dx, dy);

    if (len === 0) return { x: 0, y: 0 };

    const nx = -dy / len;
    const ny = dx / len;
    const shift = (index - (total - 1) / 2) * this.offsetStep;

    return {
      x: nx * shift,
      y: ny * shift,
    };
  }

  /** Отрисовка линий со смещением для предотвращения наложения */
  drawLines(lines, screenPosById, editorState) {
    const ctx = this.ctx;
    const style = this.styles.line;
    const palette = editorState?.transportPalette ?? this.transportPalette;
    const activeRouteId = editorState?.activeRouteId ?? null;

    const { segmentGroups, indexBySegmentKey } = this._buildSegmentLayout(lines);

    ctx.save();
    ctx.lineJoin = style.lineJoin;
    ctx.lineCap = style.lineCap;

    for (const line of lines) {
      const stops = Array.isArray(line.stops) ? line.stops : [];
      if (stops.length < 2) continue;

      const isActiveLine = activeRouteId !== null && Number(line.id) === Number(activeRouteId);
      ctx.strokeStyle = palette[line.type] ?? "#344054";
      ctx.lineWidth = isActiveLine ? style.activeLineWidth : style.lineWidth;

      for (let i = 0; i < stops.length - 1; i++) {
        const idFrom = Number(stops[i]);
        const idTo = Number(stops[i + 1]);

        const pFrom = screenPosById.get(idFrom);
        const pTo = screenPosById.get(idTo);
        if (!pFrom || !pTo) continue;

        const canonicalKey = `${Math.min(idFrom, idTo)}-${Math.max(idFrom, idTo)}`;
        const totalOnSegment = segmentGroups.get(canonicalKey)?.length ?? 1;
        const currentIdx = indexBySegmentKey.get(`${line.id}-${i}`) ?? 0;

        const offset = this._computeParallelOffset(
          pFrom,
          pTo,
          idFrom,
          idTo,
          currentIdx,
          totalOnSegment,
        );

        ctx.beginPath();
        ctx.moveTo(pFrom.x + offset.x, pFrom.y + offset.y);
        ctx.lineTo(pTo.x + offset.x, pTo.y + offset.y);
        ctx.stroke();
      }
    }

    ctx.restore();
  }

  /** Отрисовка узлов и их идентификаторов */
  drawNodes(nodes, screenPosById, editorState) {
    const ctx = this.ctx;
    const style = this.styles.node;
    const selectedId = editorState?.selectedObjectId ?? null;

    ctx.save();
    ctx.font = style.font;

    for (const node of nodes) {
      const id = Number(node.id);
      const p = screenPosById.get(id);
      if (!p) continue;

      const isSelected = selectedId !== null && Number(selectedId) === id;

      ctx.beginPath();
      ctx.arc(
        p.x,
        p.y,
        isSelected ? style.selectedRadius : style.radius,
        0,
        Math.PI * 2,
      );
      ctx.fillStyle = isSelected ? style.selectedFill : style.fill;
      ctx.fill();

      ctx.lineWidth = isSelected ? 2.5 : style.lineWidth;
      ctx.strokeStyle = isSelected ? style.selectedStroke : style.stroke;
      ctx.stroke();

      ctx.fillStyle = style.textColor;
      ctx.fillText(String(id), p.x + 8, p.y - 7);
    }

    ctx.restore();
  }
}
