// main.js
/**
 * Electron
 *    npm install --save-dev electron

 * Запуск:
 *    npm install
 *    npm start
 *    npm run dist - сборка приложения
 *    npm run build:all - сборка всех зависимостейтз
 */
import { app, BrowserWindow, ipcMain, dialog } from 'electron';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { join } from 'node:path';

import { VC } from 'vc-module';

const __filename = fileURLToPath(import.meta.url);
const __dirname = dirname(__filename);

const isDev = !app.isPackaged;
const binName = process.platform === 'win32'
  ? 'Simulation_of_the_urban_transport_system.exe'
  : 'Simulation_of_the_urban_transport_system';

const enginePath = isDev
  ? resolve(__dirname, '../Simulation_of_the_urban_transport_system/build-release', binName)
  : join(process.resourcesPath, 'bin', binName);


// Инициализируем VC с путями проекта по умолчанию.
// При необходимости скорректируйте пути под структуру ваших папок.
const vcInstance = new VC({
  enginePath,
  agglomerationPath: resolve(__dirname, '../data/agg.txt'),
  networkPath: resolve(__dirname, '../data/network.txt'),
  resultPath: resolve(__dirname, '../data/result.txt'),
});

/** @type {BrowserWindow | null} */
let mainWindow = null;

function createWindow() {
  mainWindow = new BrowserWindow({
    width: 1024,
    height: 768,
    icon: resolve(__dirname, 'resources/icons/icon.png'),
    webPreferences: {
      preload: resolve(__dirname, 'preload.js'),
      contextIsolation: true,
      nodeIntegration: false,
    },
  });

  mainWindow.loadFile('index.html');
}

// --- Обработчики IPC для VC ---

// 1. Чтение конфигурации агломерации (filePath опционален)
ipcMain.handle('vc:readAgglomeration', async (_event, filePath) => {
  return await vcInstance.readAgglomerationConfig(filePath);
});

// 2. Чтение конфигурации транспортной сети (filePath опционален)
ipcMain.handle('vc:readNetwork', async (_event, filePath) => {
  return await vcInstance.readNetworkConfig(filePath);
});

// 3. Сохранение конфигурации транспортной сети
// Обратите внимание: в новом VC порядок аргументов (networkConfig, filePath?)
ipcMain.handle('vc:saveNetwork', async (_event, networkData, filePath) => {
  return await vcInstance.saveNetworkConfig(networkData, filePath);
});

// 4. Добавление новой транспортной ветки
ipcMain.handle('vc:addTransportLine', async (_event, type, stops, filePath) => {
  return await vcInstance.addTransportLine(type, stops, filePath);
});

// 5. Запуск C++-движка с передачей логов в окно рендерера
// Запуск симуляции с привязкой к выбранной директории
ipcMain.handle('vc:runSimulation', async (event, projectDir, timeoutMs) => {
  const sender = event.sender;

  if (projectDir) {
    vcInstance.paths.agglomerationPath = join(projectDir, 'agg.txt');
    vcInstance.paths.networkPath = join(projectDir, 'network.txt');
    vcInstance.paths.resultPath = join(projectDir, 'output.txt');
  }

  return await vcInstance.runSimulation(
    {
      onStart: () => sender.send('vc:simulation-start'),
      onProgress: (logChunk) => sender.send('vc:simulation-progress', logChunk),
      onComplete: (result) => sender.send('vc:simulation-complete', result),
      onError: (error) => sender.send('vc:simulation-error', error.message),
    },
    timeoutMs,
  );
});

// Диалог выбора директории проекта
ipcMain.handle('dialog:openDirectory', async () => {
  if (!mainWindow) return null;
  const { canceled, filePaths } = await dialog.showOpenDialog(mainWindow, {
    title: 'Выберите директорию с файлами agg.txt и network.txt',
    properties: ['openDirectory'],
  });
  return canceled || filePaths.length === 0 ? null : filePaths[0];
});

// 6. Системный диалог выбора файла (удобно для кнопок "Открыть" / "Сохранить как")
ipcMain.handle('dialog:openFile', async () => {
  if (!mainWindow) return null;
  const { canceled, filePaths } = await dialog.showOpenDialog(mainWindow, {
    properties: ['openFile'],
    filters: [{ name: 'Конфигурация', extensions: ['txt', 'cfg'] }],
  });
  return canceled ? null : filePaths[0];
});

ipcMain.handle('vc:readResult', async (_event, filePath) => {
  return await vcInstance.readResult(filePath);
});


app.whenReady().then(createWindow);

app.on('window-all-closed', () => {
  if (process.platform !== 'darwin') app.quit();
});
