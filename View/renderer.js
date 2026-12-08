// renderer.js
import { View } from "./View.js";
import { EditorController } from "./view/controlers/EditorController.js";
import { PointerController } from "./view/controlers/PointerController.js";
import { RouteController } from "./view/controlers/RouteController.js";
import { NetworkModel } from "./view/model/NetworkModel.js";
import { EditorState } from "./view/model/EditorState.js";
import { Toolbar } from "./view/ui/Toolbar.js";
import { ResultModel } from "./view/model/ResultModel.js";
import { TimelineBar } from "./view/ui/TimelineBar.js";


document.addEventListener("DOMContentLoaded", async () => {
  const canvas = document.getElementById("networkCanvas");
  const bridge = window.electronBridge;

  if (!bridge) {
    console.error("electronBridge не найден. Проверьте подключение preload.js.");
    return;
  }

  // Пути можно оставить пустыми — тогда VC.ts возьмёт пути по умолчанию из main.js
  const joinPath = (dir, fileName) => `${dir.replace(/[/\\]+$/, "")}/${fileName}`;
  
  const testsPath = "/Users/mac/progects/MAI/semester_5/Project/Simulation_of_the_urban_transport_system/Tests/data";
  const testNum = 1;
  const aggPath = `${testsPath}/${testNum}/agg.txt`;
  const netPath = `${testsPath}/${testNum}/network.txt`;

  const networkModel = new NetworkModel();
  const editorState = new EditorState();

  // View больше не зависит от bridge и занимается только отрисовкой
  const resultModel = new ResultModel();
  const view = new View(canvas, networkModel, editorState, resultModel);
  const timelineBar = new TimelineBar(resultModel);
  resultModel.subscribe(() => view.render());

    // Загружает agg.txt и network.txt из выбранной директории
  const loadProjectDirectory = async (dirPath) => {
    if (!dirPath) return;

    if (editorState.isDirty) {
      const proceed = confirm(
        "В текущем network.txt есть несохранённые изменения. Открыть другую папку без сохранения?",
      );
      if (!proceed) return;
    }

    toolbar.setStatus("Загрузка файлов из папки...");

    const aggPath = joinPath(dirPath, "agg.txt");
    const netPath = joinPath(dirPath, "network.txt");

    const [agglomeration, network] = await Promise.all([
      bridge.readAgglomerationConfig(aggPath),
      bridge.readNetworkConfig(netPath),
    ]);

    resultModel.setResultData({ stops: [] });
    view.setConfigs(agglomeration, network);

    // Сохраняем путь к директории в EditorState
    editorState.setProjectDirectory(dirPath);
    editorState.setDirty(false);
    toolbar.setStatus("Проект загружен", "success");
  };

  // Обработчик кнопки "📂 Открыть папку"
  const openDirectory = async () => {
    const selectedDir = await bridge.openDirectoryDialog();
    if (selectedDir) {
      await loadProjectDirectory(selectedDir);
    }
  };


  // Перезаписывается ТОЛЬКО network.txt в текущей директории
  const saveCurrentNetwork = async () => {
    const dir = editorState.projectDirectory;
    if (!dir) throw new Error("Не выбрана директория проекта.");

    const netPath = joinPath(dir, "network.txt");
    const payload = {
      nodes: networkModel.nodes || [],
      lines: (networkModel.lines || []).filter((line) => line.stops.length > 0),
    };

    await bridge.saveNetworkConfig(netPath, payload);
  };

  const runSimulation = async () => {
      const dir = editorState.projectDirectory;
      if (!dir) throw new Error("Не выбрана директория проекта.");

      const simResult = await bridge.runSimulation(dir, 60_000);
      const parsedOutput = await bridge.readResult(simResult.resultPath);
      resultModel.setResultData(parsedOutput);
      return simResult;
  };


  const engineConsole = document.getElementById("engineConsole");
  const engineLogs = document.getElementById("engineLogs");
  const toggleLogsBtn = document.getElementById("toggleLogsBtn");
  const clearLogsBtn = document.getElementById("clearLogsBtn");

  const appendLog = (text) => {
    if (!engineLogs) return;
    engineLogs.textContent += text;
    engineLogs.scrollTop = engineLogs.scrollHeight;
  };

  toggleLogsBtn?.addEventListener("click", () => {
    engineConsole?.classList.toggle("hidden");
  });

  clearLogsBtn?.addEventListener("click", () => {
    if (engineLogs) engineLogs.textContent = "";
  });

  // Подписываемся на потоковые логи C++-движка
  bridge.onSimulationStart(() => {
    console.log("[Engine] Симуляция запущена...");
  });

  bridge.onSimulationProgress((chunk) => {
    console.log("[Engine]", chunk.trim());
  });

  bridge.onSimulationComplete((result) => {
    console.log(`[Engine] Завершено за ${result.durationMs} мс. Файл: ${result.resultPath}`);
  });

  bridge.onSimulationError((errMessage) => {
    console.error("[Engine] Ошибка:", errMessage);
  });

  // Инициализируем панель инструментов и контроллеры
  const toolbar = new Toolbar(
    editorState,
    openDirectory,
    saveCurrentNetwork,
    runSimulation,
  );

  networkModel.subscribe(({ isMutation }) => {
    if (isMutation) {
      editorState.setDirty(true);
    }
    view.render();
  });
  editorState.subscribe(() => view.render());

  const editor = new EditorController(view, networkModel, editorState);
  const route = new RouteController(view, editorState, networkModel, editor);
  const pointer = new PointerController(view, editor, route, editorState);
  editor.setMode("create_line");

  // Начальная загрузка данных
  try {
    toolbar.setStatus("Загрузка конфигурации...");
    const [agglomeration, network] = await Promise.all([
      bridge.readAgglomerationConfig(aggPath),
      bridge.readNetworkConfig(netPath),
    ]);

    view.setConfigs(agglomeration, network);
    toolbar.setStatus("Конфигурация загружена", "success");
  } catch (error) {
    console.error("--- Ошибка загрузки:", error);
    toolbar.setStatus("Ошибка загрузки файлов", "error");
  }
});



