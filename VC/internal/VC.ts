/**
 * VC.ts — управляющий модуль (View Controller).
 *
 * Ответственность:
 *  - чтение/запись конфигурационных файлов проекта;
 *  - подготовка и запуск C++-движка отдельным процессом;
 *  - отслеживание жизненного цикла симуляции через хуки.
 * 
 * Компиляция:
 *   `npm install`
 *   `npm run build`
 * 
 * Проверка исполняемого файла C++-движка:
 * chmod +x /Users/mac/progects/MAI/semester_5/Project/Simulation_of_the_urban_transport_system/build-release/Simulation_of_the_urban_transport_system
 * ls -l /Users/mac/progects/MAI/semester_5/Project/Simulation_of_the_urban_transport_system/build-release/Simulation_of_the_urban_transport_system

 */


import { access } from "node:fs/promises";
import {
  AgglomerationConfig,
  readAgglomerationConfig,
} from "./AgglomerationConfig.js";
import {
  NetworkConfig,
  TransportLine,
  TransportType,
  readNetworkConfig,
  saveNetworkConfig,
} from "./NetworkConfig.js";
import {
  EngineRunnerError,
  runCppEngine,
} from "./EngineRunner.js";
import {
  SimulationOutputData,
  readSimulationResult,
} from "./ReadResult.js";

export interface ProjectPaths {
  /** Путь к исполняемому файлу C++-движка. */
  enginePath: string;
  /** Путь к файлу конфигурации агломерации. */
  agglomerationPath: string;
  /** Путь к файлу конфигурации транспортной сети. */
  networkPath: string;
  /** Путь, куда движок запишет результаты моделирования. */
  resultPath: string;
}

export interface SimulationHooks {
  /** Вызывается перед запуском процесса (после проверки файлов). */
  onStart?: () => void;
  /** Вызывается при получении новой порции логов от движка. */
  onProgress?: (logChunk: string) => void;
  /** Вызывается при успешном завершении симуляции. */
  onComplete?: (result: SimulationResult) => void;
  /** Вызывается при возникновении ошибки на любом этапе. */
  onError?: (error: Error) => void;
}

export interface SimulationResult {
  /** Путь к файлу с результатами моделирования. */
  resultPath: string;
  /** Код завершения процесса движка. */
  exitCode: number;
  /** Время выполнения расчетов в миллисекундах. */
  durationMs: number;
  /** Итоговый лог вывода движка. */
  logs: string;
}

export class VC {
  constructor(private readonly paths: ProjectPaths) {}

  /** Чтение конфигурации агломерации. */
  async readAgglomerationConfig(
    filePath: string = this.paths.agglomerationPath,
  ): Promise<AgglomerationConfig> {
    return readAgglomerationConfig(filePath);
  }

  /** Чтение конфигурации транспортной сети. */
  async readNetworkConfig(
    filePath: string = this.paths.networkPath,
  ): Promise<NetworkConfig> {
    return readNetworkConfig(filePath);
  }

  /** Сохранение конфигурации транспортной сети. */
  async saveNetworkConfig(
    networkConfig: NetworkConfig,
    filePath: string = this.paths.networkPath,
  ): Promise<void> {
    await saveNetworkConfig(filePath, networkConfig);
  }

  /**
   * Добавляет новую транспортную ветку (линию) в текущую сеть и сохраняет файл.
   * ID новой ветки генерируется автоматически.
   */
  async addTransportLine(
    type: TransportType,
    stops: number[],
    filePath: string = this.paths.networkPath,
  ): Promise<TransportLine> {
    const config = await this.readNetworkConfig(filePath);

    const maxId = config.lines.reduce(
      (max, line) => (line.id > max ? line.id : max),
      -1,
    );

    const newLine: TransportLine = {
      id: maxId + 1,
      type,
      stops,
    };

    config.lines.push(newLine);
    await this.saveNetworkConfig(config, filePath);

    return newLine;
  }


   /**
   * Чтение и разбор файла результатов моделирования.
   */
  async readResult(
    filePath: string = this.paths.resultPath,
  ): Promise<SimulationOutputData> {
    return readSimulationResult(filePath);
  }

  /**
   * Хук запуска C++-движка.
   * Проверяет входные файлы, запускает процесс, транслирует логи и возвращает результат.
   */
  async runSimulation(
    hooks?: SimulationHooks,
    timeoutMs: number = 60_000,
  ): Promise<SimulationResult> {
    try {
      // 1. Проверяем наличие входных конфигураций перед запуском.
      await this.ensureInputFilesExist();

      hooks?.onStart?.();

      // 2. Формируем аргументы командной строки для C++-движка.
      // При необходимости порядок аргументов можно скорректировать под ваш main(argc, argv).
      const engineArgs = [
        this.paths.agglomerationPath,
        this.paths.networkPath,
        this.paths.resultPath,
      ];

      // 3. Запускаем движок и ждем завершения.
      const runResult = await runCppEngine({
        executablePath: this.paths.enginePath,
        args: engineArgs,
        timeoutMs,
        onStdout: (chunk) => hooks?.onProgress?.(chunk),
        onStderr: (chunk) => hooks?.onProgress?.(`[ERR] ${chunk}`),
      });

      // 4. Проверяем, что движок действительно создал выходной файл.
      await access(this.paths.resultPath).catch(() => {
        throw new EngineRunnerError(
          `Движок завершился успешно, но выходной файл не найден: "${this.paths.resultPath}".`,
          runResult.exitCode,
          runResult.stderr,
        );
      });

      const simulationResult: SimulationResult = {
        resultPath: this.paths.resultPath,
        exitCode: runResult.exitCode,
        durationMs: runResult.durationMs,
        logs: runResult.stdout,
      };

      hooks?.onComplete?.(simulationResult);

      return simulationResult;
    } catch (err) {
      const error = err instanceof Error ? err : new Error(String(err));
      hooks?.onError?.(error);
      throw error;
    }
  }

  /** Проверяет доступность файлов конфигурации перед стартом моделирования. */
  private async ensureInputFilesExist(): Promise<void> {
    await Promise.all([
      access(this.paths.agglomerationPath).catch(() => {
        throw new Error(
          `Файл конфигурации агломерации не найден: "${this.paths.agglomerationPath}".`,
        );
      }),
      access(this.paths.networkPath).catch(() => {
        throw new Error(
          `Файл конфигурации сети не найден: "${this.paths.networkPath}".`,
        );
      }),
    ]);
  }
}

export default VC;
