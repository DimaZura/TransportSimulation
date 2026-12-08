import test from 'node:test';
import assert from 'node:assert/strict';
import { copyFile, mkdtemp, rm, writeFile } from 'node:fs/promises';
import { tmpdir } from 'node:os';
import { join } from 'node:path';
import { VC } from '../dist/VC.js';
import { runCppEngine } from '../dist/EngineRunner.js';

async function scenario(t) {
  const dir = await mkdtemp(join(tmpdir(), 'transport vc '));
  t.after(() => rm(dir, { recursive: true, force: true }));
  const paths = {
    enginePath: process.execPath,
    agglomerationPath: join(dir, 'agg.txt'),
    networkPath: join(dir, 'network.txt'),
    resultPath: join(dir, 'output.txt'),
  };
  await copyFile(new URL('./data/0/agg.txt', import.meta.url), paths.agglomerationPath);
  await copyFile(new URL('./data/0/network.txt', import.meta.url), paths.networkPath);
  return { paths, vc: new VC(paths) };
}

test('чтение размеров карты и числа мест в районе', async t => {
  const { vc } = await scenario(t);
  const agg = await vc.readAgglomerationConfig();
  assert.deepEqual([agg.width, agg.height, agg.regions.length], [3, 3, 9]);
  assert.deepEqual(agg.regions[0], { id: 0, places: { 0: 10, 1: 5, 2: 0 } });
});

test('новая линия сохраняется вместе с исходными узлами и линиями', async t => {
  const { vc } = await scenario(t);
  const original = await vc.readNetworkConfig();
  const added = await vc.addTransportLine(2, [1, 0, 2]);
  assert.deepEqual(added, { id: 2, type: 2, stops: [1, 0, 2] });
  assert.deepEqual(await vc.readNetworkConfig(), {
    nodes: original.nodes, lines: [...original.lines, added],
  });
});

test('сеть со ссылкой на отсутствующую остановку отклоняется', async t => {
  const { vc, paths } = await scenario(t);
  await writeFile(paths.networkPath, '1\n0\n0 0\n0 0 0 0 0\n1\n0\n1\n2\n0 99\n');
  await assert.rejects(vc.readNetworkConfig(), { name: 'NetworkConfigError', message: /99/ });
});

test('неполная карта районов отклоняется', async t => {
  const { vc, paths } = await scenario(t);
  await writeFile(paths.agglomerationPath, '2 1\n0\n10 5 0\n');
  await assert.rejects(vc.readAgglomerationConfig(), { name: 'AgglomerationConfigError' });
});

test('повторный блок района в результате отклоняется', async t => {
  const { vc, paths } = await scenario(t);
  await writeFile(paths.resultPath, '1:\n  480: 3\n1:\n  481: 2\n');
  await assert.rejects(vc.readResult(), { name: 'ReadResultError', message: /Повтор/ });
});

// Node исполняет тестовую программу первым аргументом, как движок получает карту.
// Это позволяет проверить протокол дочернего процесса без платформенного бинарника.
async function processScenario(t, script) {
  const { paths } = await scenario(t);
  paths.agglomerationPath += '.cjs';
  await writeFile(paths.agglomerationPath, script);
  return { vc: new VC(paths), paths };
}

test('запуск передаёт пути, доставляет журнал и возвращает читаемый результат', async t => {
  const { vc, paths } = await processScenario(t, `
    const fs = require('node:fs');
    if (!fs.readFileSync(process.argv[2], 'utf8').trim().startsWith('3')) process.exit(2);
    fs.writeFileSync(process.argv[3], '7:\\n  480: 12\\n');
    console.log('SUCCESS');
  `);
  const events = [];
  let progress = '';
  const result = await vc.runSimulation({
    onStart: () => events.push('start'),
    onProgress: chunk => { events.push('progress'); progress += chunk; },
    onComplete: () => events.push('complete'),
  });
  assert.equal(events[0], 'start');
  assert.equal(events.at(-1), 'complete');
  assert.match(progress, /SUCCESS/);
  assert.equal(result.exitCode, 0);
  assert.equal(result.resultPath, paths.resultPath);
  assert.deepEqual(await vc.readResult(), { stops: [{ regionId: 7, entries: [{ time: 480, workload: 12 }] }] });
});

test('отсутствие входного файла вызывает onError до запуска процесса', async t => {
  const { vc, paths } = await scenario(t);
  await rm(paths.networkPath);
  const events = [];
  await assert.rejects(vc.runSimulation({
    onStart: () => events.push('start'),
    onError: err => events.push(err.message),
  }), /конфигурации сети/);
  assert.equal(events.length, 1);
  assert.match(events[0], /network\.txt/);
});

test('ошибка процесса сохраняет код завершения и stderr', async t => {
  const { vc } = await processScenario(t, "console.error('bad input'); process.exit(7);");
  await assert.rejects(vc.runSimulation(), { name: 'EngineRunnerError', exitCode: 7, stderr: /bad input/ });
});

test('завершение без выходного файла вызывает ошибку', async t => {
  const { vc } = await processScenario(t, 'process.exit(0);');
  await assert.rejects(vc.runSimulation(), /выходной файл не найден/);
});

test('зависший процесс останавливается по тайм-ауту', { timeout: 5000 }, async () => {
  await assert.rejects(runCppEngine({
    executablePath: process.execPath, args: ['-e', 'setInterval(() => {}, 1000)'], timeoutMs: 100,
  }), { name: 'EngineRunnerError', message: /Превышено время/ });
});
