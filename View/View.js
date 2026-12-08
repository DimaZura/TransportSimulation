// View.js — отрисовка транспортной сети на Canvas.

import { GridRenderer } from "./view/canvas/GridRenderer.js";
import { NetworkView } from "./view/canvas/NetworkView.js";
import { HitTester } from "./view/canvas/HitTester.js";

export class View {
  constructor(canvas, networkModel, editorState, resultModel = null) {
    if (!canvas) throw new Error("View: canvas не найден");

    this.canvas = canvas;
    this.ctx = canvas.getContext("2d");

    this.networkModel = networkModel;
    this.editorState = editorState;
    this.resultModel = resultModel;
    this.hitTester = new HitTester();

    this.agglomerationConfig = null;
    this.gridSize = 25;
    this.padding = 40;

    this.gridRenderer = new GridRenderer(this.ctx);
    this.networkView = new NetworkView(this.ctx, editorState);

    this.resizeObserver = new ResizeObserver(() => this.render());
    this.resizeObserver.observe(canvas);
    this.render();
  }

  /**
   * Динамический геттер для обратной совместимости с контроллерами.
   */
  get networkConfig() {
    return {
      nodes: this.networkModel.nodes || [],
      lines: this.networkModel.lines || [],
    };
  }

  setConfigs(agglomerationConfig, networkConfig) {
    this.agglomerationConfig = agglomerationConfig;

    if (networkConfig) {
      this.networkModel.setRawData(networkConfig);
    }

    this.render();
  }

  render() {
    const rect = this.canvas.getBoundingClientRect();
    const width = Math.max(1, rect.width);
    const height = Math.max(1, rect.height);
    const dpr = window.devicePixelRatio || 1;

    this.canvas.width = Math.round(width * dpr);
    this.canvas.height = Math.round(height * dpr);
    const ctx = this.ctx;
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    ctx.fillStyle = "#fff";
    ctx.fillRect(0, 0, width, height);
    this.drawGrid(width, height);

    this.gridRenderer.draw(this.agglomerationConfig, width, height, this.padding);

    const nodes = this.networkModel.nodes;
    if (!nodes || nodes.length === 0) {
      this.drawMessage("Загрузите конфигурацию транспортной сети", width, height);
      return;
    }

    const transform = this.createTransform(nodes, width, height);
    this.networkView.draw(
      this.networkModel,
      transform,
      this.editorState,
      this.resultModel,
      this.agglomerationConfig,
    );
  }

  drawGrid(width, height) {
    const ctx = this.ctx;
    ctx.save();
    ctx.strokeStyle = "#e7eaf0";
    ctx.lineWidth = 1;
    ctx.beginPath();
    for (let x = 0.5; x < width; x += this.gridSize) {
      ctx.moveTo(x, 0);
      ctx.lineTo(x, height);
    }
    for (let y = 0.5; y < height; y += this.gridSize) {
      ctx.moveTo(0, y);
      ctx.lineTo(width, y);
    }
    ctx.stroke();
    ctx.restore();
  }

  createTransform(nodes, width, height) {
    const agg = this.agglomerationConfig;

    const maxX = agg?.width ?? Math.max(...nodes.map((n) => Number(n.x)));
    const maxY = agg?.height ?? Math.max(...nodes.map((n) => Number(n.y)));
    const minX = 0;
    const minY = 0;

    const dataW = Math.max(maxX - minX, 1);
    const dataH = Math.max(maxY - minY, 1);
    const availW = Math.max(width - 2 * this.padding, 1);
    const availH = Math.max(height - 2 * this.padding, 1);
    const scale = Math.min(availW / dataW, availH / dataH);
    const offsetX = (availW - dataW * scale) / 2;
    const offsetY = (availH - dataH * scale) / 2;

    return (node) => ({
      x: this.padding + offsetX + (Number(node.x) + 0.5 - minX) * scale,
      y: this.padding + offsetY + (Number(node.y) + 0.5 - minY) * scale,
    });
  }

  getRegionAtCoordinates(mouseX, mouseY) {
    const rect = this.canvas.getBoundingClientRect();
    const width = Math.max(1, rect.width);
    const height = Math.max(1, rect.height);

    return this.hitTester.getRegionAt(
      mouseX,
      mouseY,
      this.agglomerationConfig,
      width,
      height,
      this.padding,
    );
  }

  drawMessage(message, width, height) {
    this.ctx.save();
    this.ctx.fillStyle = "#667085";
    this.ctx.font = "14px sans-serif";
    this.ctx.textAlign = "center";
    this.ctx.fillText(message, width / 2, height / 2);
    this.ctx.restore();
  }

  destroy() {
    this.resizeObserver.disconnect();
  }
}
