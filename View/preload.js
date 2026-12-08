// preload.js
const { contextBridge, ipcRenderer } = require('electron');

contextBridge.exposeInMainWorld('electronBridge', {
  // Чтение и сохранение конфигураций
  readAgglomerationConfig: (filePath) =>
    ipcRenderer.invoke('vc:readAgglomeration', filePath),

  readNetworkConfig: (filePath) =>
    ipcRenderer.invoke('vc:readNetwork', filePath),

  saveNetworkConfig: (filePath, networkData) =>
    ipcRenderer.invoke('vc:saveNetwork', networkData, filePath),

  addTransportLine: (type, stops, filePath) =>
    ipcRenderer.invoke('vc:addTransportLine', type, stops, filePath),

  openDirectoryDialog: () =>
    ipcRenderer.invoke('dialog:openDirectory'),


  openFileDialog: () =>
    ipcRenderer.invoke('dialog:openFile'),

  readResult: (filePath) => ipcRenderer.invoke('vc:readResult', filePath),


  // Запуск C++-движка и подписка на события прогресса
  runSimulation: (projectDir, timeoutMs) =>
    ipcRenderer.invoke('vc:runSimulation', projectDir, timeoutMs),

  onSimulationStart: (cb) =>
    ipcRenderer.on('vc:simulation-start', () => cb()),

  onSimulationProgress: (cb) =>
    ipcRenderer.on('vc:simulation-progress', (_e, log) => cb(log)),

  onSimulationComplete: (cb) =>
    ipcRenderer.on('vc:simulation-complete', (_e, res) => cb(res)),

  onSimulationError: (cb) =>
    ipcRenderer.on('vc:simulation-error', (_e, err) => cb(err)),
});
