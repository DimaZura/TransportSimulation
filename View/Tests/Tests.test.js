import test from 'node:test';
import assert from 'node:assert/strict';
import { NetworkModel } from '../view/model/NetworkModel.js';
import { EditorState } from '../view/model/EditorState.js';
import { ResultModel } from '../view/model/ResultModel.js';
import { NetworkView } from '../view/canvas/NetworkView.js';

function network() {
  const model = new NetworkModel();
  assert.equal(model.setRawData({
    nodes: [{ id: 0, x: 0, y: 0 }, { id: 1, x: 1, y: 0 }],
    lines: [{ id: 0, type: 1, stops: [0, 1] }],
  }), true);
  return model;
}

test('повторный щелчок по занятой клетке не создаёт второй узел', () => {
  const model = network();
  const events = [];
  model.subscribe(event => events.push(event));
  const node = model.addNode(2, 0, { 3: 20 });
  assert.equal(node.id, 2);
  assert.equal(node.capacity[3], 20);
  assert.equal(model.addNode(2, 0), node);
  assert.equal(model.getNodeByGridCoords(2, 0), node);
  assert.equal(model.nodes.length, 3);
  assert.deepEqual(events, [{ isMutation: true }]);
});

test('некорректная загрузка сохраняет ранее открытую сеть', () => {
  const model = network();
  const before = structuredClone({ nodes: model.nodes, lines: model.lines });
  const invalid = { nodes: [], lines: [{ id: 1, type: 2, stops: [99] }] };
  assert.equal(model.setRawData(invalid), false);
  assert.deepEqual({ nodes: model.nodes, lines: model.lines }, before);
});

test('обратный перегон того же типа отклоняется, другой вид транспорта допускается', () => {
  const model = network();
  assert.equal(model.addLineConnection(1, 0, 1), null);
  assert.deepEqual(model.addLineConnection(1, 0, 2), { id: 1, type: 2, stops: [1, 0] });
  assert.equal(model.lines.length, 2);
});

test('редактор добавляет и снимает последнюю остановку маршрута', () => {
  const model = network();
  const line = model.createEmptyLine(3);
  assert.equal(model.addStopToLine(line.id, 0), true);
  assert.equal(model.addStopToLine(line.id, 1), true);
  assert.equal(model.addStopToLine(line.id, 1), false);
  assert.equal(model.addStopToLine(line.id, 99), false);
  assert.deepEqual(line.stops, [0, 1]);
  assert.equal(model.removeLastStopFromLine(line.id), 1);
  assert.deepEqual(line.stops, [0]);
});

test('открытие другого проекта сбрасывает выбор, операцию и признак правки', () => {
  const state = new EditorState();
  state.setProjectDirectory('first');
  state.setSelectedObject(0);
  state.setActiveRouteId(1);
  state.setActiveOperation('drawing_segment');
  state.setDirty(true);
  state.setProjectDirectory('second');
  assert.equal(state.projectDirectory, 'second');
  assert.equal(state.isDirty, false);
  assert.equal(state.activeOperation, null);
  assert.equal(state.activeRouteId, null);
  assert.equal(state.selectedObjectId, null);
});

test('результат индексируется по району и минуте, новая загрузка сбрасывает старые значения', () => {
  const result = new ResultModel();
  result.setResultData({ stops: [
    { regionId: 7, entries: [{ time: 12, workload: 4 }, { time: 9, workload: 18 }] },
    { regionId: 8, entries: [{ time: 12, workload: 3 }] },
  ] });
  assert.deepEqual(result.timeline, [9, 12]);
  assert.equal(result.maxWorkload, 18);
  result.setCurrentTime(12);
  assert.equal(result.getWorkloadAt(7), 4);
  assert.equal(result.getWorkloadAt(8), 3);
  assert.equal(result.getWorkloadAt(7, 10), 0);
  result.setResultData({ stops: [] });
  assert.equal(result.hasData, false);
  assert.equal(result.currentTime, 0);
  assert.equal(result.getWorkloadAt(7, 9), 0);
});

test('карта подписывает очередь по району узла только в минуту с нагрузкой', () => {
  const result = new ResultModel();
  result.setResultData({ stops: [{ regionId: 7, entries: [{ time: 480, workload: 12 }] }] });
  const labels = [];
  const ctx = {
    save() {}, restore() {}, beginPath() {}, arc() {}, fill() {}, stroke() {}, roundRect() {},
    measureText: () => ({ width: 10 }), fillText: (text, x) => labels.push([text, x]),
  };
  const view = new NetworkView(ctx);
  const nodes = [{ id: 42, x: 1, y: 1 }];
  const positions = new Map([[42, { x: 80, y: 60 }]]);
  const agg = { width: 2, regions: [{ id: 0 }, { id: 1 }, { id: 2 }, { id: 7 }] };
  result.setCurrentTime(480);
  view.drawStopWorkloads(nodes, positions, result, agg);
  assert.deepEqual(labels, [['12', 80]]);
  labels.length = 0;
  result.setCurrentTime(481);
  view.drawStopWorkloads(nodes, positions, result, agg);
  assert.deepEqual(labels, []);
});
